#include <Arduino.h>
#include <Preferences.h>
#include <atomic>
#include <dirent.h>
#include <sys/stat.h>
#include <esp_ota_ops.h>
#include <esp_vfs_fat.h>
#include <sdmmc_cmd.h>
#include <driver/sdmmc_host.h>
#include <driver/i2s_std.h>
#include "P4Display.h"
#include "P4Touch.h"
#include "HudTheme.h"
#include "AmigaView.h"
#include "AmigaScale.h"
#include "RomImage.h"
#include "AudioOutput.h"
#include "AmigaBLE.h"
#include "AmigaStartup.h"
SET_LOOP_TASK_STACK_SIZE(32768);
extern "C" {
#include "src/emu/amiga.h"
}
P4Display display;P4Touch touch;Preferences prefs;
std::atomic<bool> active{false},busy{false},audioBusy{false},machineReady{false},joyMode{false};
std::atomic<uint8_t> audioVolume{20};
std::atomic<uint32_t> frames{0},coreMicros{0};QueueHandle_t inputQueue=nullptr;
uint8_t rotation=1;bool controls=false,menu=true,keyboard=false,shiftKey=false,screenDirty=true;
String message="SD-Karte: /amiga/roms und /amiga/disks";
constexpr int MaxFiles=32;String roms[MaxFiles],disks[MaxFiles];int romCount=0,diskCount=0,romIndex=0;int selectedDisks[5]={-1,-1,-1,-1,-1};
DiskDropdown::State diskDropdown;
bool tasksReady=false,displayReady=false;uint32_t measuredSpeed=0;bool speedMeasured=false;
sdmmc_card_t*card=nullptr;uint8_t *chip=nullptr,*slow=nullptr,*romRaw=nullptr,*romWork=nullptr,*extRaw=nullptr,*extWork=nullptr;void*picture=nullptr,*tables=nullptr;
i2s_chan_handle_t audioOut=nullptr;
struct Input{uint8_t type,source,code,buttons;int16_t dx,dy;};
void sendInput(Input i){if(inputQueue)xQueueSend(inputQueue,&i,0);}
void bleMouse(int x,int y,uint8_t buttons){sendInput({0,2,0,buttons,int16_t(x),int16_t(y)});}
// Boot-HID US keys -> Amiga raw codes. F12 switches keyboard/joystick.
static const uint8_t keyMap[0x68]={
0,0,0,0,33,54,52,35,19,36,37,38,24,39,40,41,56,55,25,26,17,20,34,21,23,53,18,51,22,50,2,3,4,5,6,7,8,9,10,11,69,70,66,67,65,12,13,27,28,14,44,42,43,1,57,58,59,0,81,82,83,84,85,86,87,88,89,90,96,0,0,0,0,0,0,0,71,0,0,79,80,78,77,91,93,94,75,95,68,30,31,32,46,47,48,62,63,64,16,61,49,0,0,92};
void scan(const char*folder,String*names,int&count,const char*extension){count=0;DIR*d=opendir(folder);if(!d)return;dirent*e;while((e=readdir(d))&&count<MaxFiles){String n=e->d_name,lower=n;lower.toLowerCase();if(n.length()<96&&lower.endsWith(extension)&&n[0]!='.'&&!(String(extension)==".rom"&&lower.indexOf("-ext.")>=0))names[count++]=n;}closedir(d);std::sort(names,names+count);}
void scanFiles(){String previous[5];for(int i=0;i<5;++i)if(selectedDisks[i]>=0&&selectedDisks[i]<diskCount)previous[i]=disks[selectedDisks[i]];scan("/sdcard/amiga/roms",roms,romCount,".rom");scan("/sdcard/amiga/disks",disks,diskCount,".adf");romIndex=romCount?std::min(romIndex,romCount-1):0;for(int i=0;i<5;++i){selectedDisks[i]=-1;for(int j=0;j<diskCount;++j)if(previous[i].length()&&disks[j]==previous[i]){selectedDisks[i]=j;break;}}message=romCount?"ROM und ADF waehlen, dann START":"Kein ROM in /amiga/roms gefunden";screenDirty=true;}
void pauseMachine(){active=false;while(busy.load()||audioBusy.load())delay(1);if(machineReady)amiga_floppy_flush();digitalWrite(30,HIGH);}
void returnHome(){pauseMachine();auto*p=esp_partition_find_first(ESP_PARTITION_TYPE_APP,ESP_PARTITION_SUBTYPE_APP_OTA_0,nullptr);if(p&&esp_ota_set_boot_partition(p)==ESP_OK){prefs.putBool("returnhome",true);delay(50);ESP.restart();}message="Ticker-Firmware in app0 nicht gefunden";menu=true;screenDirty=true;}
void drainInput(){Input e;static uint8_t buttons[3]{},joy=0;while(xQueueReceive(inputQueue,&e,0)==pdTRUE){if(e.type==0){buttons[e.source%3]=e.buttons;amiga_mouse(e.dx,e.dy,buttons[0]|buttons[1]|buttons[2]);}else if(e.type==2)amiga_type(String(char(e.code)).c_str());else if(e.type==3)amiga_key(e.code,e.buttons);else if(e.type==4){joyMode=!joyMode;joy=0;amiga_joystick(0);for(uint8_t code:{uint8_t(0x4c),uint8_t(0x4d),uint8_t(0x4e),uint8_t(0x4f),uint8_t(0x40)})amiga_key(code,false);}else{
 if(e.code==0x45){if(e.buttons){joyMode=!joyMode;joy=0;amiga_joystick(0);for(uint8_t code:{uint8_t(0x4c),uint8_t(0x4d),uint8_t(0x4e),uint8_t(0x4f),uint8_t(0x40)})amiga_key(code,false);}continue;}
 if(joyMode){uint8_t bit=e.code==0x52?AMIGA_JOY_UP:e.code==0x51?AMIGA_JOY_DOWN:e.code==0x50?AMIGA_JOY_LEFT:e.code==0x4f?AMIGA_JOY_RIGHT:e.code==0x2c?AMIGA_JOY_FIRE:0;if(bit){if(e.buttons)joy|=bit;else joy&=~bit;amiga_joystick(joy);continue;}}
 if(e.code>=0xe0&&e.code<=0xe7){static const uint8_t mods[]={0x63,0x60,0x64,0x66,0x63,0x61,0x65,0x67};amiga_key(mods[e.code-0xe0],e.buttons);}else if(e.code<sizeof(keyMap)&&keyMap[e.code])amiga_key(keyMap[e.code]-1,e.buttons);
 }}}
void emulatorTask(void*){for(;;){if(!active){busy=false;vTaskDelay(2);continue;}busy=true;if(!active){busy=false;continue;}int64_t start=esp_timer_get_time();drainInput();amiga_run_frame();++frames;if(frames%100==0&&amiga_floppy_dirty())amiga_floppy_flush();coreMicros.fetch_add(uint32_t(esp_timer_get_time()-start),std::memory_order_relaxed);busy=false;int64_t spare=1000000/amiga_screen_hz()-(esp_timer_get_time()-start);vTaskDelay(pdMS_TO_TICKS(spare>1000?spare/1000:1));}}
void audioTask(void*){
 int16_t samples[1024];AmigaAudio::Output output;bool primed=false;uint32_t underruns=0,writeErrors=0,lastLog=0;
 for(;;){
  if(!active||!audioOut){primed=false;output.reset();vTaskDelay(5);continue;}
  audioBusy=true;if(!active){audioBusy=false;continue;}
  if(!primed&&amiga_audio_pending()>=4096)primed=true;
  int got=primed?amiga_audio_render(samples,512):0;
  if(primed&&got<512){++underruns;primed=false;}
  output.process(samples,512,got,audioVolume.load());
  size_t offset=0;const size_t bytes=sizeof(samples);
  while(offset<bytes&&active){size_t written=0;auto err=i2s_channel_write(audioOut,reinterpret_cast<uint8_t*>(samples)+offset,bytes-offset,&written,100);offset+=written;if(err!=ESP_OK||!written){++writeErrors;break;}}
  audioBusy=false;
  if(millis()-lastLog>=10000){lastLog=millis();Serial.printf("AMIGA AUDIO: pending=%d underruns=%lu write_errors=%lu frames=%lu\n",amiga_audio_pending(),(unsigned long)underruns,(unsigned long)writeErrors,(unsigned long)frames.load());}
 }
}
void startAudio(){if(audioOut)return;AmigaStartup::mark("Audio initialisieren");i2s_chan_config_t c=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1,I2S_ROLE_MASTER);c.dma_desc_num=12;c.dma_frame_num=256;if(i2s_new_channel(&c,&audioOut,nullptr)!=ESP_OK)return;i2s_std_config_t s{};s.clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(AMIGA_AUDIO_HZ);s.slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO);s.gpio_cfg.mclk=I2S_GPIO_UNUSED;s.gpio_cfg.bclk=GPIO_NUM_22;s.gpio_cfg.ws=GPIO_NUM_21;s.gpio_cfg.dout=GPIO_NUM_23;s.gpio_cfg.din=I2S_GPIO_UNUSED;if(i2s_channel_init_std_mode(audioOut,&s)!=ESP_OK||i2s_channel_enable(audioOut)!=ESP_OK){i2s_del_channel(audioOut);audioOut=nullptr;}else if(xTaskCreatePinnedToCore(audioTask,"amiga-audio",6144,nullptr,3,nullptr,0)!=pdPASS){i2s_channel_disable(audioOut);i2s_del_channel(audioOut);audioOut=nullptr;Serial.println("AMIGA AUDIO: task allocation failed");}}
uint8_t*memory(size_t n){return static_cast<uint8_t*>(heap_caps_malloc(n,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));}
size_t readROM(const String&path,uint8_t*dest,size_t cap){
 FILE*f=fopen(path.c_str(),"rb");if(!f){Serial.printf("ROM OPEN ERROR: %s errno=%d\n",path.c_str(),errno);return 0;}
 if(fseek(f,0,SEEK_END)){fclose(f);return 0;}long length=ftell(f);if(length<=0||size_t(length)>cap||fseek(f,0,SEEK_SET)){Serial.printf("ROM SIZE/SEEK ERROR: %s size=%ld cap=%u\n",path.c_str(),length,unsigned(cap));fclose(f);return 0;}
 // SDMMC reads go through a small internal buffer, never directly into PSRAM.
 alignas(32) uint8_t block[512];setvbuf(f,nullptr,_IONBF,0);size_t total=0;
 while(total<size_t(length)){size_t wanted=std::min<size_t>(sizeof(block),size_t(length)-total),got=fread(block,1,wanted,f);if(!got)break;memcpy(dest+total,block,got);total+=got;if((total&16383)==0)delay(1);}
 bool complete=total==size_t(length)&&!ferror(f);Serial.printf("ROM READ: %s %u/%ld bytes %s\n",path.c_str(),unsigned(total),length,complete?"OK":"SHORT/ERROR");fclose(f);return complete?total:0;
}
void startMachine(){if(AmigaBLE::state==AmigaBLE::Starting||AmigaBLE::state==AmigaBLE::Connecting){message="Bluetooth startet noch - bitte kurz warten";screenDirty=true;return;}pauseMachine();machineReady=false;AmigaStartup::mark("Emulator Speicher");if(!inputQueue){message="Eingabequeue nicht verfuegbar";screenDirty=true;return;}if(!card||!romCount){message="SD-Karte und Kickstart-ROM erforderlich";screenDirty=true;return;}
 if(!chip)chip=memory(2*1024*1024);if(!slow)slow=memory(512*1024);if(!romRaw)romRaw=memory(RomImage::MaxFile);if(!romWork)romWork=memory(512*1024);if(!picture)picture=memory(amiga_picture_size());if(!tables)tables=memory(AMIGA_OPCODE_TABLES_SIZE);
 if(!chip||!slow||!romRaw||!romWork||!picture||!tables){message="Nicht genug PSRAM fuer Amiga";screenDirty=true;return;}
 AmigaStartup::mark("ROM lesen");String path="/sdcard/amiga/roms/"+roms[romIndex];size_t size=readROM(path,romRaw,RomImage::MaxFile);if(!size){message="ROM nicht vollstaendig lesbar: serielle Diagnose";screenDirty=true;return;}
 bool encrypted=RomImage::encoded(romRaw,size);if(encrypted){auto*key=memory(16384);size_t keySize=key?readROM("/sdcard/amiga/roms/rom.key",key,16384):0;if(!keySize){if(key)free(key);message="ROM verschluesselt: rom.key fehlt / unlesbar";screenDirty=true;return;}RomImage::decrypt(romRaw,size,key,keySize);free(key);}
 auto info=RomImage::normalize(romRaw,size);Serial.printf("ROM CHECK: bytes=%u normalized=%u header=%02X%02X%02X%02X sum=%08lX swap=%d trim=%d version=%u.%u error=%d\n",unsigned(size),unsigned(info.size),size>=4?romRaw[0]:0,size>=4?romRaw[1]:0,size>=4?romRaw[2]:0,size>=4?romRaw[3]:0,(unsigned long)info.sum,info.swapped,info.trimmed,info.major,info.minor,int(info.error));
 if(info.error!=RomImage::Error::None){message=encrypted?"rom.key passt nicht / ROM beschaedigt":RomImage::message(info.error);screenDirty=true;return;}size=info.size;
 amiga_config_t cfg{};cfg.model=AMIGA_A500;cfg.chip=chip;cfg.chip_size=512*1024;cfg.slow=slow;cfg.slow_size=512*1024;cfg.kickstart=romRaw;cfg.rom=romWork;cfg.kickstart_size=size;cfg.picture=picture;cfg.opcode_tables=tables;
 String lower=roms[romIndex];lower.toLowerCase();if(lower.startsWith("aros")&&lower.indexOf("ext")<0){if(!extRaw)extRaw=memory(512*1024);if(!extWork)extWork=memory(512*1024);if(!extRaw||!extWork||readROM("/sdcard/amiga/roms/aros-ext.rom",extRaw,512*1024)!=512*1024){message="AROS benoetigt aros-ext.rom (512 KB)";screenDirty=true;return;}cfg.extension=extRaw;cfg.ext_rom=extWork;cfg.ecs=true;cfg.chip_size=2*1024*1024;cfg.slow_size=0;}
 AmigaStartup::mark("Amiga-Kern initialisieren");if(!amiga_init(&cfg)){message="ROM vom Emulator abgelehnt: serielle Diagnose";screenDirty=true;return;}
 AmigaStartup::mark("ADF Laufwerke");for(int n=0;n<4;++n){int selected=selectedDisks[n];if(selected>=0){String file="/sdcard/amiga/disks/"+disks[selected];if(!amiga_floppy_insert(n,file.c_str())){message="ADF konnte nicht geladen werden: "+disks[selected];screenDirty=true;return;}}else amiga_floppy_eject(n);}
 AmigaStartup::mark("Emulatortask anlegen");if(!tasksReady){tasksReady=xTaskCreatePinnedToCore(emulatorTask,"amiga-68000",32768,nullptr,1,nullptr,0)==pdPASS;if(!tasksReady){message="Emulatortask: interner Speicher fehlt";screenDirty=true;return;}}startAudio();AmigaStartup::mark("Emulation starten");prefs.putString("rom",roms[romIndex]);xQueueReset(inputQueue);machineReady=true;amiga_audio_enable(true);menu=false;controls=false;keyboard=false;active=true;digitalWrite(30,audioOut?LOW:HIGH);screenDirty=true;
}
using Rect=AmigaView::Rect;
Rect view(){return AmigaView::viewport(display.width(),display.height(),keyboard);}
void chrome(){AmigaView::chrome(display);}
bool mountDisk(int drive,int selected){if(selected<0){amiga_floppy_eject(drive);return amiga_floppy_path(drive)==nullptr;}String path="/sdcard/amiga/disks/"+disks[selected];return amiga_floppy_insert(drive,path.c_str());}
bool diskUsed(int selected,int except){if(selected<0)return false;for(int i=0;i<5;++i)if(i!=except&&selectedDisks[i]==selected)return true;return false;}
bool chooseDisk(int slot,int next){if(slot<0||slot>=5||next< -1||next>=diskCount)return false;if(diskUsed(next,slot)){message="Diese Diskette ist schon einem Platz zugeordnet";return false;}int old=selectedDisks[slot];if(old==next)return true;if(slot<4&&machineReady&&!mountDisk(slot,next)){mountDisk(slot,old);message="ADF-Wechsel fehlgeschlagen - bisherige Auswahl bleibt";return false;}selectedDisks[slot]=next;message=slot<4&&machineReady?"Diskette gewechselt; FORTSETZEN waehlen":"Auswahl aktualisiert";return true;}
void dropdownTouch(int x,int y){int slot=diskDropdown.slot;for(int i=0;i<3;++i)if(AmigaView::dropdownControl(display.width(),display.height(),slot,i).hit(x,y)){if(i==2)diskDropdown.close();else diskDropdown.move(i==0?-1:1,diskCount,display.height());screenDirty=true;return;}for(int i=0;i<DiskDropdown::visible(display.height());++i)if(AmigaView::dropdownItem(display.width(),display.height(),slot,i).hit(x,y)){int chosen=diskDropdown.item(i,diskCount,display.height());if(chosen>=-1&&chooseDisk(slot,chosen))diskDropdown.close();screenDirty=true;return;}if(!AmigaView::dropdownBox(display.width(),display.height(),slot).hit(x,y)){diskDropdown.close();screenDirty=true;}}

void swapReserve(){if(!machineReady){message="Amiga zuerst starten";return;}int old=selectedDisks[0],reserve=selectedDisks[4];if(reserve<0){message="Bitte zuerst Reserve-ADF waehlen";return;}if(!mountDisk(0,reserve)){mountDisk(0,old);message="Reserve konnte nicht geladen werden";return;}selectedDisks[0]=reserve;selectedDisks[4]=old;message="DF0 und Reserve getauscht; MENU setzt fort";}
void drawMenu(){String r="ROM: "+(romCount?roms[romIndex]:String("FEHLT"));String labels[5];const char*names[5];for(int i=0;i<5;++i){labels[i]=(i<4?String("DF")+i+": ":String("RESERVE: "))+(selectedDisks[i]>=0?disks[selectedDisks[i]]:String("LEER"));names[i]=labels[i].c_str();}char status[140];snprintf(status,sizeof(status),"BLE %s | TEMPO %s | VOL %u%%",AmigaBLE::status(),(speedMeasured?String(measuredSpeed)+"%":String("--")).c_str(),audioVolume.load());AmigaView::menu(display,r.c_str(),names,message.c_str(),status,machineReady.load());if(diskDropdown.active()){const char*files[MaxFiles];for(int i=0;i<diskCount;++i)files[i]=disks[i].c_str();AmigaView::dropdown(display,diskDropdown,files,diskCount,selectedDisks);}}

void resumeMachine(){if(!machineReady){message="Bitte zuerst ROM mit STARTEN booten";screenDirty=true;return;}if(AmigaBLE::state==AmigaBLE::Starting||AmigaBLE::state==AmigaBLE::Connecting){message="Maus wird verbunden - bitte kurz warten";screenDirty=true;return;}menu=false;controls=false;keyboard=false;active=true;digitalWrite(30,audioOut?LOW:HIGH);screenDirty=true;}
void resetMachine(){if(!machineReady){message="Noch keine Amiga-Sitzung gestartet";screenDirty=true;return;}pauseMachine();amiga_reset();resumeMachine();}
void menuAction(int action){switch(action){case AmigaView::Start:startMachine();break;case AmigaView::Resume:resumeMachine();break;case AmigaView::Reset:resetMachine();break;case AmigaView::Swap:swapReserve();break;case AmigaView::Pair:AmigaBLE::request();break;case AmigaView::Forget:AmigaBLE::forget();break;case AmigaView::Rescan:if(card)scanFiles();break;case AmigaView::Home:returnHome();break;case AmigaView::Rom:if(romCount)romIndex=(romIndex+1)%romCount;break;}screenDirty=true;}
const char*const*keyRows=AmigaView::keyRows;
void drawKeyboard(){AmigaView::keyboard(display,shiftKey);}
void tapKey(int x,int y){int top=display.height()-184,row=(y-top)/34,col=(x-16)/((display.width()-32)/10);if(y<top||y>=top+176||x<16||x>=display.width()-16)return;if(row<4){if(col>=0&&col<int(strlen(keyRows[row]))){char c=keyRows[row][col];if(shiftKey)c=toupper(c);sendInput({2,1,uint8_t(c),0,0,0});}}else{col=(x-16)/((display.width()-32)/5);if(col==0){shiftKey=!shiftKey;screenDirty=true;}else{char c=col==1?' ':col==2?'\n':col==3?'\x1b':'\b';if(col==3){sendInput({3,1,0x45,1,0,0});sendInput({3,1,0x45,0,0,0});}else sendInput({2,1,uint8_t(c),0,0,0});}}}
void amigaSetup(){Serial.begin(115200);Serial.println("AMI500-CROWPANEL-P4-20261215-V1");Serial.println("AMIGA DASHBOARD / HD21.1");AmigaStartup::begin();pinMode(0,INPUT_PULLUP);pinMode(30,OUTPUT);digitalWrite(30,HIGH);prefs.begin("amiga",false);Preferences main;main.begin("newsticker",true);rotation=main.getUChar("rotation",1)&3;Hud::applyTheme(main.getUChar("theme",DisplayTheme::Dashboard));bool inv=main.getBool("inverted",true),swap=main.getBool("swaprb",false);audioVolume=prefs.getUChar("volume",main.getUChar("podvol",20));if(audioVolume>100)audioVolume=20;main.end();AmigaStartup::mark("Display initialisieren");if(!display.begin()){Serial.println("Display fehlgeschlagen");return;}displayReady=true;display.setRotation(rotation);display.setColorOptions(inv,swap);AmigaStartup::mark("Touch initialisieren");touch.begin();AmigaStartup::mark("Eingabequeue anlegen");inputQueue=xQueueCreate(64,sizeof(Input));
 AmigaStartup::mark("SD Karte einbinden");sdmmc_host_t host=SDMMC_HOST_DEFAULT();
 // The C6 ESP-Hosted radio owns slot 1. Card CLK43/CMD44/D0=39 use slot 0.
 static_assert(CONFIG_ESP_HOSTED_SDIO_SLOT != SDMMC_HOST_SLOT_0,"SD card and C6 must use different SDMMC slots");
 host.slot=SDMMC_HOST_SLOT_0;host.flags=SDMMC_HOST_FLAG_1BIT|SDMMC_HOST_FLAG_DEINIT_ARG;host.max_freq_khz=10000;
 Serial.printf("AMIGA BUSES: SD card slot=%d, C6 slot=%d\n",host.slot,CONFIG_ESP_HOSTED_SDIO_SLOT);sdmmc_slot_config_t slot=SDMMC_SLOT_CONFIG_DEFAULT();slot.width=1;slot.clk=GPIO_NUM_43;slot.cmd=GPIO_NUM_44;slot.d0=GPIO_NUM_39;slot.d1=slot.d2=slot.d3=slot.d4=slot.d5=slot.d6=slot.d7=GPIO_NUM_NC;slot.flags|=SDMMC_SLOT_FLAG_INTERNAL_PULLUP;esp_vfs_fat_sdmmc_mount_config_t mount{};mount.format_if_mount_failed=false;mount.max_files=8;mount.allocation_unit_size=16384;auto err=esp_vfs_fat_sdmmc_mount("/sdcard",&host,&slot,&mount,&card);if(err!=ESP_OK)message="SD-Karte nicht erreichbar (FAT32, kein Formatieren)";else{scanFiles();String saved=prefs.getString("rom","");for(int i=0;i<romCount;++i)if(roms[i]==saved)romIndex=i;}
 AmigaBLE::begin(bleMouse);if(!inputQueue){message="Eingabequeue: interner Speicher fehlt";}else if(AmigaStartup::fault.length())message=AmigaStartup::fault;AmigaStartup::mark("Menue bereit");screenDirty=true;
}
void amigaLoop(){if(!displayReady){if(digitalRead(0)==LOW)returnHome();delay(100);return;}AmigaBLE::tick(menu);static int lastBLE=-1;if(lastBLE!=AmigaBLE::state.load()){lastBLE=AmigaBLE::state.load();if(menu)screenDirty=true;}static bool wasTouch=false,gestureOnView=false;static int lastX=0,lastY=0,moved=0;static uint32_t lastDraw=0,tapUntil=0;static uint8_t heldButton=0;static bool bootHeld=false;bool boot=digitalRead(0)==LOW;if(boot&&!bootHeld){pauseMachine();menu=true;screenDirty=true;}bootHeld=boot;
 bool pressed=touch.touched();auto pt=touch.logical(rotation);if(pressed&&!wasTouch){moved=0;lastX=pt.x;lastY=pt.y;gestureOnView=!menu&&view().hit(pt.x,pt.y)&&!(controls&&pt.y<100)&&!AmigaView::edge(pt.y)&&!(keyboard&&pt.y>=display.height()-184);
  if(!menu&&AmigaView::edge(pt.y)){controls=!controls;if(!controls)keyboard=false;gestureOnView=false;screenDirty=true;}
  else if(!menu&&controls&&pt.y>=34&&pt.y<96){int col=(pt.x-16)/((display.width()-32)/9);if(pt.x>=16&&col>=0&&col<9){if(col==0)returnHome();if(col==1){pauseMachine();menu=true;screenDirty=true;}if(col==2)resetMachine();if(col==3){keyboard=!keyboard;screenDirty=true;}if(col==4||col==5){heldButton=col==4?1:2;sendInput({0,1,0,heldButton,0,0});}if(col==6)sendInput({4,1,0,0,0,0});if(col==7||col==8){int v=int(audioVolume.load())+(col==7?-5:5);audioVolume=std::max(0,std::min(100,v));prefs.putUChar("volume",audioVolume.load());screenDirty=true;}}}
  else if(menu){if(diskDropdown.active())dropdownTouch(pt.x,pt.y);else{for(int i=0;i<5;++i)if(AmigaView::diskRow(display.width(),display.height(),i).hit(pt.x,pt.y)){diskDropdown.open(i,selectedDisks[i],display.height());screenDirty=true;}if(!diskDropdown.active())for(int i=0;i<AmigaView::ActionCount;++i)if(AmigaView::action(display.width(),display.height(),i).hit(pt.x,pt.y))menuAction(i);}}
  else if(keyboard&&pt.y>=display.height()-184)tapKey(pt.x,pt.y);
 }else if(pressed&&wasTouch&&!menu&&(gestureOnView||heldButton)&&view().hit(pt.x,pt.y)){int dx=pt.x-lastX,dy=pt.y-lastY;moved+=abs(dx)+abs(dy);sendInput({0,1,0,heldButton,int16_t(dx),int16_t(dy)});lastX=pt.x;lastY=pt.y;}
 if(!pressed&&wasTouch){if(heldButton){heldButton=0;sendInput({0,1,0,0,0,0});}else if(!menu&&gestureOnView&&view().hit(lastX,lastY)&&moved<8){sendInput({0,1,0,1,0,0});tapUntil=millis()+90;}}
 wasTouch=pressed;if(tapUntil&&int32_t(millis()-tapUntil)>=0){sendInput({0,1,0,0,0,0});tapUntil=0;}
 static AmigaScale::Mapping scaling;static AmigaScale::FrameKey videoKey;static bool forceVideo=true;static uint32_t videoMicros=0,videoFrames=0;bool redrawOverlay=screenDirty;if(screenDirty)forceVideo=true;
 if(screenDirty){if(menu)drawMenu();else{display.fillScreen(Hud::BACKGROUND);}screenDirty=false;}
 if(!menu&&machineReady&&millis()-lastDraw>=40){lastDraw=millis();uint32_t drawStart=esp_timer_get_time();uint32_t signature=amiga_screen_signature();auto v=view();int sw=amiga_screen_width(),sh=amiga_screen_height();
  if(scaling.configure(sw,sh,v.w,v.h)&&videoKey.update(signature,v.w,v.h,sw,sh,controls,forceVideo)){forceVideo=false;redrawOverlay=true;uint16_t line[1440],scaled[1024];int lastSource=-1;
   for(int y=0;y<v.h;++y){if(controls&&y<100)continue;int sy=scaling.sourceY(y);if(sy!=lastSource){amiga_render_line_rgb565(sy,line);scaling.row(line,scaled);lastSource=sy;}display.drawRGBBitmap(v.x,v.y+y,scaled,v.w,1);if((y&63)==0)delay(1);}++videoFrames;
  }videoMicros+=uint32_t(esp_timer_get_time()-drawStart);
 }
 if(!menu&&controls&&redrawOverlay){display.fillRect(0,0,display.width(),100,Hud::BACKGROUND);Hud::fitText(display,24,5,display.width()-48,"AMIGA 500 // OBEN TIPPEN: AUSBLENDEN",Hud::ORANGE,2);const char*names[]={"HOME","MENU","RST","KEYS","L","R","JOY","V-","V+"};for(int i=0;i<9;++i)AmigaView::button(display,AmigaView::toolbar(display.width(),i),names[i]);if(keyboard)drawKeyboard();}
 uint32_t flushStart=esp_timer_get_time();display.flush();videoMicros+=uint32_t(esp_timer_get_time()-flushStart);
 static uint32_t perfAt=0,perfFrames=0,perfCore=0,perfVideo=0,perfDraws=0;uint32_t now=millis();
 if(!active){perfAt=now;perfFrames=frames.load();perfCore=coreMicros.load();perfVideo=videoMicros;perfDraws=videoFrames;}
 else if(now-perfAt>=10000){uint32_t elapsed=now-perfAt,n=frames.load()-perfFrames,draws=videoFrames-perfDraws;uint32_t fps10=n*10000/elapsed;measuredSpeed=fps10*10/amiga_screen_hz();speedMeasured=true;Serial.printf("AMIGA PERF: emu_fps=%lu.%lu speed=%lu%% core_us=%lu video_us=%lu draw_fps=%lu.%lu internal=%u\n",(unsigned long)(fps10/10),(unsigned long)(fps10%10),(unsigned long)(fps10*10/amiga_screen_hz()),(unsigned long)(n?(coreMicros.load()-perfCore)/n:0),(unsigned long)(draws?(videoMicros-perfVideo)/draws:0),(unsigned long)(draws*1000/elapsed),(unsigned long)((draws*10000/elapsed)%10),unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)));perfAt=now;perfFrames=frames.load();perfCore=coreMicros.load();perfVideo=videoMicros;perfDraws=videoFrames;}
 delay(2);
}
