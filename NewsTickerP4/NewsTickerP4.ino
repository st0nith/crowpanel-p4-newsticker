/* Elecrow CrowPanel Advanced 9.0 V1.2 (AP074), ESP32-P4 + ESP32-C6. */
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#include "P4Display.h"
#include "P4Touch.h"
#include <esp_system.h>
#include <esp_heap_caps.h>
#include <time.h>
#include <atomic>
#include "FeedParser.h"
#include "HudTheme.h"
#include "SportsAdapters.h"
#include "DisplayPages.h"
#include "TickerMotion.h"
#include "NewsSelection.h"
#include "FourNewsView.h"
#include "EsperView.h"
#include "CooperativeClient.h"
#include "NetworkGate.h"
#include "LeagueParsers.h"
#include "LeagueView.h"
#include "DashboardView.h"
#include "HomeView.h"
#include "FavoritesView.h"
#include "FavoritesParsers.h"
struct NetworkScheduler {
  static uint32_t now(){return millis();}
  static void pause(){vTaskDelay(1);}
};

SET_LOOP_TASK_STACK_SIZE(16384);

#define DISPLAY_INVERTED 0
constexpr int MAX_FEEDS = 8, PER_FEED = 6;
uint16_t &BG=Hud::BACKGROUND,&WHITE=Hud::TEXT,&ACCENT=Hud::ORANGE;
P4Display tft;
GFXcanvas16* tickerCanvas=nullptr;
P4Touch touch;
constexpr uint8_t PAGE_BUTTON_PIN=35;
WebServer server(80);
Preferences prefs;
SemaphoreHandle_t guard;
TaskHandle_t feedTaskHandle=nullptr;
struct FeedSetting { String name, url; };
struct FeedResult { String title[PER_FEED], status; uint8_t count = 0; uint32_t updated = 0; };
void fetchFeed(const String& url, FeedResult& result);
FeedSetting feeds[MAX_FEEDS];
FeedResult results[MAX_FEEDS];
String wifiSSID, wifiPassword, adminPassword, csrf, apName;
uint32_t generation = 1, requestSerial = 1, intervalSeconds = 300;
uint8_t stepPixels = 2, displayRotation = 1;
bool setupAPEnabled=true;
bool apRunning = false, displayInverted=DISPLAY_INVERTED, swapRedBlue=false;
bool colorTestActive=false, colorTestNeedsRedraw=true;
uint32_t restartAt = 0, credentialsUntil = 0;

uint8_t activePage=DisplayPages::Home;
bool touchReady=false;
std::atomic<bool> pageDirty{true};
std::atomic<bool> amigaInstalling{false};
Leagues::State *leagueStates=nullptr,*leagueScratch=nullptr,*leagueSnapshot=nullptr,*leagueDay=nullptr;
std::atomic<uint8_t> leagueFocus{255};
std::atomic<uint32_t> leagueRefresh{1};
std::atomic<uint32_t> leagueGeneration[6]{};
void initLeagues();
void pollLeagueWorker();
bool pollFavoritesWorker();
void drawLeaguePage();
void drawDashboard(uint32_t now);
void pollPageSwitch();
String podcastWebSection();
void podcastAction(int button);
String podcastDiagnosticText();

constexpr uint32_t TRACE_MAGIC=0x4e545332;
struct RuntimeTrace {uint32_t magic,page,stage,uptime,heap;};
RTC_NOINIT_ATTR RuntimeTrace retainedTrace;
RuntimeTrace previousTrace={};
uint32_t bootResetReason=0;
constexpr uint32_t ALLOC_MAGIC=0x4e544132;
struct AllocationFailure {uint32_t magic,bytes,caps;};
RTC_NOINIT_ATTR AllocationFailure retainedAllocation;
AllocationFailure previousAllocation={};
void allocationFailed(size_t bytes,uint32_t caps,const char*) {
  retainedAllocation.magic=0;
  retainedAllocation.bytes=uint32_t(bytes);retainedAllocation.caps=caps;
  retainedAllocation.magic=ALLOC_MAGIC;
}
std::atomic<uint8_t> workerStage{0};
std::atomic<uint32_t> lowMemorySkips{0};
const char* resetName(uint32_t reason) {
  switch(reason) {
    case ESP_RST_POWERON:return "Einschalten / Versorgung";
    case ESP_RST_EXT:return "Externer Reset";
    case ESP_RST_SW:return "Software-Neustart";
    case ESP_RST_PANIC:return "Absturz / Panic";
    case ESP_RST_INT_WDT:return "Interrupt-Watchdog";
    case ESP_RST_TASK_WDT:return "Task-Watchdog";
    case ESP_RST_WDT:return "Watchdog";
    case ESP_RST_DEEPSLEEP:return "Aufwachen";
    case ESP_RST_BROWNOUT:return "Brownout / Unterspannung";
    default:return "Unbekannt";
  }
}
const char* pageName(uint32_t page) {
  if(page==DisplayPages::Amiga)return "Amiga 500";
  if(page==DisplayPages::Favorites)return "Meine Teams";
  if(page==DisplayPages::Home)return "Hauptseite";
  if(page==DisplayPages::Podcast)return "Podcasts";
  if(page>=DisplayPages::NHL&&page<=DisplayPages::NBA)return Leagues::names[page-DisplayPages::NHL];
  return page==DisplayPages::Dashboard?"News + Sport / Uebersicht":"News";
}
const char* stageName(uint32_t stage) {
  const char* names[]={"Leerlauf","RSS-Abruf","Haie / DEL / CHL","DEG / DEL2","Schalke","Penguins / NHL","Kraken / NHL","Steelers / NFL","Liga NHL","Liga DEL","Liga DEL2","Liga Bundesliga","Liga NFL","Liga NBA"};
  return stage<14?names[stage]:stage<23?Favorites::teams[stage-14].name:"Unbekannt";
}
void beginDiagnostics() {
  bootResetReason=esp_reset_reason();
  if(bootResetReason!=ESP_RST_POWERON && retainedTrace.magic==TRACE_MAGIC && retainedTrace.page<DisplayPages::Count && retainedTrace.stage<23)previousTrace=retainedTrace;
  if(bootResetReason!=ESP_RST_POWERON && retainedAllocation.magic==ALLOC_MAGIC)previousAllocation=retainedAllocation;
  retainedAllocation={};
  heap_caps_register_failed_alloc_callback(allocationFailed);
  retainedTrace={TRACE_MAGIC,DisplayPages::News,0,0,0};
  Serial.printf("\nCROWPANEL-P4-9-V12-HD21.2 | Reset: %s (%u)\n",resetName(bootResetReason),(unsigned)bootResetReason);
}
void tickDiagnostics() {
  static uint32_t sampledAt=0;static uint8_t sampledPage=255;
  uint32_t now=millis();
  if(activePage==sampledPage && now-sampledAt<1000)return;
  sampledAt=now;sampledPage=activePage;
  retainedTrace.magic=0;
  retainedTrace.page=activePage;retainedTrace.stage=workerStage.load();
  retainedTrace.uptime=now/1000;retainedTrace.heap=ESP.getFreeHeap();
  retainedTrace.magic=TRACE_MAGIC;
}

String randomKey() {
  char s[17]; snprintf(s, sizeof(s), "%08lx%08lx", (unsigned long)esp_random(), (unsigned long)esp_random());
  return String(s);
}
String escaped(String s) {
  s.replace("&", "&amp;"); s.replace("<", "&lt;"); s.replace(">", "&gt;");
  s.replace("\"", "&quot;"); s.replace("'", "&#39;"); return s;
}
String asciiText(String s) {
  const char* from[] = {"ä","ö","ü","Ä","Ö","Ü","ß","–","—","„","“","”","’","…","\xc2\xa0"};
  const char* to[] = {"ae","oe","ue","Ae","Oe","Ue","ss","-","-","\"","\"","\"","'","..."," "};
  for (size_t i=0; i<sizeof(from)/sizeof(from[0]); ++i) s.replace(from[i], to[i]);
  String out;
  for (size_t i=0; i<s.length(); ++i) {
    uint8_t c=s[i]; if (c>=32 && c<127) out += char(c);
    else if (c>=192) out += '?';
  }
  return out;
}
void applyDisplayColors() {
  tft.setColorOptions(displayInverted,swapRedBlue);
  colorTestNeedsRedraw=true;pageDirty=true;
}
uint8_t storedStartPage() {
  return DisplayPages::valid(prefs.getUChar("startpage",prefs.getBool("sportstart",false)?DisplayPages::Dashboard:DisplayPages::Home));
}
void loadSettings() {
  prefs.begin("newsticker", false);
  // Retire old camera page before reusing page 3 for NHL.
  bool retiredCamera=prefs.isKey("hacfg")||prefs.isKey("hakey");
  if(retiredCamera&&prefs.getUChar("startpage",0)==3)prefs.putUChar("startpage",DisplayPages::News);
  // Remove only the retired camera integration's credentials and trigger key.
  if(prefs.isKey("hacfg"))prefs.remove("hacfg");
  if(prefs.isKey("hakey"))prefs.remove("hakey");
  uint8_t previousPage=prefs.getUChar("startpage",prefs.getBool("sportstart",false)?1:0);
  prefs.putUChar("startpage",DisplayPages::startup(previousPage,prefs.getUChar("pagesver",5),prefs.isKey("startpage")||prefs.isKey("sportstart")));
  prefs.putUChar("pagesver",6);
  if(!prefs.getBool("dashstyle1",false)){prefs.putUChar("theme",DisplayTheme::Dashboard);prefs.putBool("dashstyle1",true);}
  Hud::applyTheme(prefs.getUChar("theme",DisplayTheme::Dashboard));
  adminPassword = prefs.getString("admin", "");
  if (adminPassword.isEmpty()) { adminPassword = randomKey(); prefs.putString("admin", adminPassword); }
  setupAPEnabled=prefs.getBool("setupap",true);
  displayRotation=prefs.getUChar("rotation",1);
  if(displayRotation>3) displayRotation=1;
  displayInverted=prefs.getBool("inverted",DISPLAY_INVERTED);
  swapRedBlue=prefs.getBool("swaprb",false);
  activePage=storedStartPage();
  {Preferences ap;ap.begin("amiga",false);if(ap.getBool("returnhome",false)){activePage=DisplayPages::Home;ap.putBool("returnhome",false);}ap.end();}
  csrf = randomKey();
  wifiSSID=prefs.getString("ssid", ""); wifiPassword=prefs.getString("wifi", "");
  intervalSeconds=prefs.getUInt("interval", 300);
  if (intervalSeconds<60 || intervalSeconds>3600) intervalSeconds=300;
  stepPixels=prefs.getUChar("speed", 2);
  if (stepPixels<1 || stepPixels>5) stepPixels=2;
  bool saved=prefs.getBool("saved", false);
  for (int i=0; i<MAX_FEEDS; ++i) {
    String n="n"+String(i), u="u"+String(i);
    feeds[i].name=prefs.getString(n.c_str(), ""); feeds[i].url=prefs.getString(u.c_str(), "");
    results[i].status="Noch nicht geladen";
  }
  if (!saved) {
    feeds[0]={"tagesschau.de", "https://www.tagesschau.de/infoservices/alle-meldungen-100~rss2.xml"};
    feeds[1]={"heise online", "https://www.heise.de/rss/heise.rdf"};
    feeds[2]={"sportschau.de", "https://www.sportschau.de/index~rss2.xml"};
  }
}
void startAP() {
  if (!setupAPEnabled || apRunning) return;
  WiFi.mode(WIFI_AP_STA);
  apRunning=WiFi.softAP(apName.c_str(), adminPassword.c_str());
  credentialsUntil=millis()+60000;
  Serial.printf("Setup-WLAN: %s\nPasswort: %s\nAdresse: http://192.168.4.1\n", apName.c_str(), adminPassword.c_str());
}
bool authenticated() {
  if (server.authenticate("admin", adminPassword.c_str())) return true;
  server.requestAuthentication(); return false;
}
bool validPost() {
  if (!authenticated()) return false;
  if (server.arg("csrf") != csrf) { server.send(403,"text/plain","Ungueltige Sitzung. Seite neu laden."); return false; }
  return true;
}
#include "AmigaLaunch.h"
void sendWebNotice(const char* message,const char* label){
 String h="<!doctype html><html lang='de'><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>CrowPanel</title><style>body{color-scheme:dark;font:16px/1.6 system-ui;background:#0c0d10;color:#f7f6f3;margin:10vh auto;padding:24px;max-width:680px}main{border:1px solid #4d4d53;border-radius:24px;padding:32px;background:linear-gradient(145deg,#202127,#35211d)}a{display:inline-block;background:#ff9e0c;color:#fff;border-radius:30px;padding:12px 24px;text-decoration:none}</style><main><h1>CrowPanel</h1><p>";
 h+=escaped(message);h+="</p><a href='/'>";h+=escaped(label);h+="</a></main></html>";if(Hud::dashboard()){h.replace("#0c0d10","#040813");h.replace("#f7f6f3","#e8f6ff");h.replace("#4d4d53","#254c5e");h.replace("#202127","#0c1526");h.replace("#35211d","#3c2048");h.replace("#ff9e0c","#31e7ec");h.replace("color:#fff;","color:#040813;");}server.send(200,"text/html; charset=utf-8",h);
}
void sendPage() {
  if (!authenticated()) return;
  String h; h.reserve(16000);
  h=F(R"HUD(<!doctype html><html lang='de'><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>News // Terminal</title><style>
:root{color-scheme:dark;--orange:#ff9d00;--line:#343733;--muted:#9d9f96}*{box-sizing:border-box}body{font:15px/1.55 ui-monospace,SFMono-Regular,Consolas,monospace;background:#10120f;color:#edeedf;max-width:900px;margin:40px auto;padding:0 22px;background-image:linear-gradient(#ffffff03 1px,transparent 1px);background-size:100% 6px}header{display:flex;align-items:center;gap:22px;border-bottom:1px solid var(--line);padding:0 0 24px;margin-bottom:24px}.mark{width:50px;height:50px;border:3px solid var(--orange);border-radius:50%;position:relative;flex-shrink:0;box-shadow:0 0 0 6px #ff9d0010}.mark:after{content:'+';position:absolute;inset:0;text-align:center;font-size:32px;line-height:42px;color:var(--orange)}.eyebrow{font-size:11px;letter-spacing:.18em;color:var(--orange);margin:0 0 5px}h1{font:500 clamp(22px,5vw,34px)/1.2 system-ui;margin:0;letter-spacing:.06em}fieldset{background:#171a16;border:1px solid var(--line);border-left:3px solid var(--orange);border-radius:0;margin:28px 0;padding:20px}legend{color:var(--orange);padding:0 10px;font-size:12px;text-transform:uppercase;letter-spacing:.12em}label{display:block;margin:14px 0 6px;font-size:12px;letter-spacing:.04em}input,select{font:inherit;width:100%;padding:12px;border:1px solid #494d43;border-radius:0;background:#0e100d;color:#f2f2e8}input[type=checkbox]{width:auto;accent-color:var(--orange);margin-right:10px}input:focus,select:focus{outline:2px solid var(--orange);outline-offset:2px}button{font:700 12px ui-monospace,monospace;letter-spacing:.09em;text-transform:uppercase;background:var(--orange);color:#16190f;padding:15px 22px;border:1px solid var(--orange);border-radius:0;cursor:pointer;margin:10px 0}button:hover{background:#ffc464}button:focus-visible{outline:2px solid white;outline-offset:4px}small{display:block;font-size:12px;color:var(--muted);line-height:1.7}.feed{padding:0 0 20px;margin-bottom:16px;border-bottom:1px solid var(--line)}.feed:last-child{border:0;margin:0;padding-bottom:0}.status{margin-top:8px;color:#bbc1ad}.status:before{content:'// ';color:var(--orange)}p{max-width:76ch}.connection{border:1px solid var(--line);border-left:3px solid var(--orange);padding:12px 16px;color:var(--muted);font-size:12px}@media(max-width:520px){body{margin:24px auto;padding:0 14px}fieldset{padding:14px}.mark{width:38px;height:38px}.mark:after{line-height:30px;font-size:26px}}

/* Compact rectangular HUD modules, matching the display. */
:root{--orange:#ff8800;--line:#6b665e;--muted:#b6b0a5}body{font-family:"Arial Narrow","Roboto Condensed",Arial,sans-serif;background:#1b1916;color:#eee9dd;background-image:none}header{position:relative;border-bottom:5px solid var(--orange);padding-bottom:28px}header:after{content:"";position:absolute;bottom:5px;left:0;right:0;height:9px;background:repeating-linear-gradient(90deg,#eee9dd 0 18px,transparent 18px 22px)}.mark{border:0;border-radius:0;background:var(--orange);box-shadow:none}.mark:after{color:#fff}.eyebrow{color:var(--muted)}h1{font-family:"Arial Narrow",Arial,sans-serif;font-weight:300}fieldset{background:#2b2823;border:1px solid var(--line);border-left:5px solid var(--orange);position:relative}legend{background:var(--orange);color:#fff;padding:3px 12px;font-weight:600}input,select{background:#1b1916;border-color:#716b60;color:#eee9dd}button{background:var(--orange);color:#fff;font-family:inherit;font-size:13px;font-weight:600}button:hover{background:#ff9e2c}.status:before{content:'▰ ';}.connection{background:#2b2823;border-left:5px solid var(--orange)}

html[data-theme=blade]{--orange:#31e7ec;--line:#254c5e;--muted:#8faec5;--pink:#f145b2}html[data-theme=blade] body{color:#e8f6ff;background-color:#040813;background-image:linear-gradient(#31e7ec09 1px,transparent 1px),linear-gradient(90deg,#f145b209 1px,transparent 1px);background-size:40px 40px}html[data-theme=blade] header{border-bottom-color:var(--pink)}html[data-theme=blade] header:after{background:repeating-linear-gradient(90deg,var(--orange) 0 18px,transparent 18px 22px)}html[data-theme=blade] .mark{border:2px solid var(--orange);border-radius:50%;background:#0c1526;box-shadow:0 0 0 5px #f145b220,0 0 24px #31e7ec30}html[data-theme=blade] .mark:after{color:var(--pink)}html[data-theme=blade] h1{color:#e8f6ff;text-shadow:0 0 20px #31e7ec45}html[data-theme=blade] fieldset,html[data-theme=blade] .connection{background:#0c1526;border-color:var(--line);border-left-color:var(--orange);box-shadow:inset 0 1px #31e7ec25}html[data-theme=blade] legend{background:#0c1526;border:1px solid var(--pink);color:var(--orange)}html[data-theme=blade] input,html[data-theme=blade] select{background:#040813;border-color:var(--line);color:#e8f6ff}html[data-theme=blade] button{background:var(--orange);border-color:var(--orange);color:#040813}html[data-theme=blade] button:hover{background:#efb34f;border-color:#efb34f;color:#040813}html[data-theme=blade] .connection{border-left-color:var(--pink)}html[data-theme=blade] .eyebrow{color:var(--pink)}

html[data-theme=cyber]{--orange:#28e0d2;--line:#255960;--muted:#a4a6b7;--red:#ff3963}html[data-theme=cyber] body{background:#07080e;color:#f6f2db;font-family:ui-monospace,monospace;background-image:repeating-linear-gradient(135deg,transparent 0 80px,#ff396306 80px 81px);max-width:1060px}html[data-theme=cyber] header{border:0;border-left:8px solid var(--orange);padding:20px 24px 30px;background:#14131e}html[data-theme=cyber] header:after{height:6px;bottom:0;background:linear-gradient(90deg,var(--red) 0 35%,transparent 35% 40%,var(--orange) 40%)}html[data-theme=cyber] .mark{border:0;border-radius:0;background:var(--orange);clip-path:polygon(15% 0,100% 0,100% 85%,85% 100%,0 100%,0 15%)}html[data-theme=cyber] .mark:after{content:'77';font:bold 23px/50px monospace;color:#07080e}html[data-theme=cyber] .eyebrow{color:var(--red)}html[data-theme=cyber] h1{font-family:monospace;font-weight:900;letter-spacing:-.04em;color:var(--orange)}html[data-theme=cyber] fieldset{background:#14131e;border:1px solid var(--line);border-left:6px solid var(--red);margin:32px 0;padding:24px;box-shadow:8px 8px 0 #28e0d20a}html[data-theme=cyber] legend{background:var(--orange);color:#07080e;font-weight:900;transform:skewX(-8deg);padding:5px 16px}html[data-theme=cyber] input,html[data-theme=cyber] select{background:#07080e;border:0;border-bottom:2px solid var(--line);color:#f6f2db}html[data-theme=cyber] button{background:var(--orange);color:#07080e;border:0;font:900 13px monospace;clip-path:polygon(8px 0,100% 0,100% calc(100% - 8px),calc(100% - 8px) 100%,0 100%,0 8px)}html[data-theme=cyber] button:hover{background:#ff3963;color:#07080e}html[data-theme=cyber] .connection{background:#14131e;border-left-color:var(--red)}
html[data-theme=dashboard]{--orange:#31e7ec;--line:#254c5e;--muted:#8faec5}html[data-theme=dashboard] body{font:15px/1.6 system-ui,-apple-system,sans-serif;background:#040813;color:#e8f6ff;max-width:1100px;background-image:radial-gradient(ellipse at 75% 100%,#f145b23d,transparent 65%)}html[data-theme=dashboard] header{border:0;padding:16px 0 24px}html[data-theme=dashboard] header:after{display:none}html[data-theme=dashboard] .mark{border-radius:16px;background:linear-gradient(145deg,#76f1f4,#31e7ec);box-shadow:0 6px 24px #31e7ec26}html[data-theme=dashboard] .mark:after{color:#040813}html[data-theme=dashboard] h1{font:600 clamp(25px,5vw,36px)/1.2 system-ui;letter-spacing:-.03em}html[data-theme=dashboard] .eyebrow{letter-spacing:.1em;color:var(--muted)}html[data-theme=dashboard] fieldset{background:linear-gradient(155deg,#0c1526,#0a1120 65%,#3c2048);border:1px solid var(--line);border-radius:24px;padding:24px;margin:22px 0;box-shadow:inset 0 1px #ffffff08,0 12px 30px #00000020}html[data-theme=dashboard] legend{background:#0c1526;color:#e8f6ff;border-radius:12px;padding:5px 12px;font:600 12px system-ui;letter-spacing:.04em}html[data-theme=dashboard] input,html[data-theme=dashboard] select{background:#040813;border:1px solid #254c5e;border-radius:12px;color:#e8f6ff;min-height:46px}html[data-theme=dashboard] input[type=checkbox]{min-height:0}html[data-theme=dashboard] button{font:600 14px system-ui;letter-spacing:0;text-transform:none;border-radius:999px;background:linear-gradient(#76f1f4,#31e7ec);border:1px solid #aef9fb;box-shadow:0 4px 18px #31e7ec20;color:#040813;min-height:46px}html[data-theme=dashboard] button:hover{background:#aef9fb}html[data-theme=dashboard] .connection{border:1px solid var(--line);border-radius:16px;background:#0c1526}html[data-theme=dashboard] label{font-size:13px;letter-spacing:0}html[data-theme=dashboard] .status:before{content:'● ';} @media(min-width:850px){html[data-theme=dashboard] fieldset{padding:28px 32px}html[data-theme=dashboard] .feed{display:grid;grid-template-columns:1fr 2fr;gap:8px 18px}html[data-theme=dashboard] .feed label{grid-column:1}html[data-theme=dashboard] .feed input{grid-column:2}} @media(max-width:520px){html[data-theme=dashboard] fieldset{padding:18px;border-radius:20px}html[data-theme=dashboard] header{gap:16px}html[data-theme=dashboard] button{width:100%}}
@media(min-width:850px){html[data-theme=dashboard] body{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:20px 24px}html[data-theme=dashboard] body>header,html[data-theme=dashboard] body>p,html[data-theme=dashboard] body>fieldset:nth-of-type(2),html[data-theme=dashboard] body>form[action="/save"],html[data-theme=dashboard] body>form[action="/password"],html[data-theme=dashboard] body>form[action="/page"],html[data-theme=dashboard] body>form[action="/color-test"],html[data-theme=dashboard] body>form[action="/refresh"]{grid-column:1/-1}html[data-theme=dashboard] body>form>fieldset,html[data-theme=dashboard] body>fieldset{margin:0;min-width:0}html[data-theme=dashboard] body>form{min-width:0}html[data-theme=dashboard] body>p{margin:0}html[data-theme=dashboard] .feed small{grid-column:2}}
html[data-theme=dashboard] fieldset{min-width:0;max-width:100%}html[data-theme=dashboard] legend{max-width:100%;overflow-wrap:anywhere}html[data-theme=dashboard] input,html[data-theme=dashboard] select,html[data-theme=dashboard] button{min-width:0;max-width:100%}html[data-theme=dashboard] p,html[data-theme=dashboard] small,html[data-theme=dashboard] a{overflow-wrap:anywhere}@media(min-width:850px){html[data-theme=dashboard] body{align-items:start}html[data-theme=dashboard] body>form[action="/save"]>fieldset+fieldset{margin-top:24px}html[data-theme=dashboard] .feed>*{min-width:0}}
html[data-theme=dashboard] button{display:inline-flex;align-items:center;justify-content:center;vertical-align:middle;line-height:1.25;padding:12px 22px;min-height:48px;text-align:center}html[data-theme=dashboard] input:not([type=checkbox]):not([type=hidden]),html[data-theme=dashboard] select{height:48px;line-height:normal;padding:0 12px;vertical-align:middle}html[data-theme=dashboard] input[type=file]{height:auto!important;min-height:48px;padding:10px 12px!important;line-height:1.4!important}html[data-theme=dashboard] input[type=checkbox]{vertical-align:middle}html[data-theme=dashboard] legend{line-height:20px;padding:5px 12px}html[data-theme=dashboard] .mark:after{display:grid;place-items:center;line-height:1} @media(min-width:850px){html[data-theme=dashboard] .feed{align-items:center}html[data-theme=dashboard] .feed label{margin:0}}
</style><header><div class='mark' aria-hidden='true'></div><div><p class='eyebrow'>FIELD INTELLIGENCE // RSS CONTROL</p><h1>NEWS // TERMINAL</h1></div></header><p>Feeds bearbeiten, speichern – der Ticker lädt die Änderungen automatisch. Zum Entfernen beide Felder einer Quelle leeren.</p>)HUD");
  if(Hud::dashboard()){h.replace("<html lang='de'>","<html lang='de' data-theme='dashboard'>");h.replace("NEWS // TERMINAL","Dein Dashboard");h.replace("FIELD INTELLIGENCE // RSS CONTROL","CROWPANEL / EINSTELLUNGEN");}
  if(Hud::cyber())h.replace("<html lang='de'>","<html lang='de' data-theme='cyber'>");
  if(Hud::blade()||Hud::esper())h.replace("<html lang='de'>","<html lang='de' data-theme='blade'>");
  h += "<form method='post' action='/theme'><input type='hidden' name='csrf' value='"+csrf+"'><fieldset><legend>Design / Theme</legend><label>Darstellung für Display und Webinterface</label><select name='theme'>";
  for(uint8_t i=0;i<DisplayTheme::Count;++i)h += "<option value='"+String(i)+"'"+(Hud::currentTheme==i?" selected":"")+">"+DisplayTheme::name(i)+"</option>";
  h += "</select><button>Theme übernehmen</button><small>Wird sofort übernommen und bleibt nach einem Neustart gespeichert.</small></fieldset></form>";
  h += "<fieldset><legend>Amiga 500</legend><p>Eigener Betriebsmodus mit Bluetooth-Maus, Touch und Bildschirmtasten. ROM und ADF-Dateien auf microSD erforderlich.</p><small>"+String(AmigaInstall::ready()?"Amiga-Firmware installiert":"Amiga-Firmware noch nicht installiert")+"</small><form method='post' action='/amiga-install?csrf="+csrf+"' enctype='multipart/form-data'><label>Firmware/Before-v3/Amiga500P4-app.bin installieren</label><input type='file' name='firmware' accept='.bin' required><button>Amiga-Firmware installieren</button></form></fieldset>";
  h += "<fieldset><legend>Gerätediagnose · CROWPANEL-P4-9-V12-HD21.2</legend><p>Letzter Reset: "+escaped(resetName(bootResetReason))+"</p>";
  if(previousTrace.magic==TRACE_MAGIC)h += "<small>Vor dem Neustart: "+String(pageName(previousTrace.page))+" · "+stageName(previousTrace.stage)+" · Laufzeit "+String(previousTrace.uptime)+" s</small>";
  h += "<small>Freier Speicher: "+String(ESP.getFreeHeap())+" Byte · <a style='color:var(--orange)' href='/diagnostics'>Diagnose als Text öffnen</a></small></fieldset>";
  h += "<p class='connection'>WLAN: "+escaped(WiFi.status()==WL_CONNECTED?WiFi.SSID():String("nicht verbunden"))+" · Gerät: "+escaped(WiFi.localIP().toString())+"</p>";
  h += "<form method='post' action='/save'><input type='hidden' name='csrf' value='"+csrf+"'><fieldset><legend>Nachrichtenquellen · RSS / Atom</legend><small>Auf der Newsseite laufen vier unterschiedliche Quellen parallel. Jede Zeile scrollt unabhaengig vollstaendig durch. Dafuer muessen mindestens vier Quellen Meldungen liefern; fehlende Quellen werden als WARTE angezeigt. News + Sport zeigt weiterhin zwei Newszeilen.</small>";
  xSemaphoreTake(guard, portMAX_DELAY);
  for (int i=0; i<MAX_FEEDS; ++i) {
    h += "<div class='feed'><label>Quelle "+String(i+1)+" · Name</label><input maxlength='32' name='n"+String(i)+"' value='"+escaped(feeds[i].name)+"'>";
    h += "<label>Feed-Adresse</label><input type='url' maxlength='400' name='u"+String(i)+"' placeholder='https://…' value='"+escaped(feeds[i].url)+"'>";
    h += "<small class='status'>"+escaped(results[i].status);
    if (results[i].updated) h += " · letzter Erfolg vor "+String((millis()-results[i].updated)/60000)+" Min.";
    h += "</small></div>";
  }
  xSemaphoreGive(guard);
  h += "</fieldset><fieldset><legend>Anzeige</legend><label>Abrufintervall in Sekunden (60–3600)</label><input type='number' min='60' max='3600' name='interval' value='"+String(intervalSeconds)+"'>";
  h += "<label>Laufgeschwindigkeit (1 langsam – 5 schnell)</label><input type='number' min='1' max='5' name='speed' value='"+String(stepPixels)+"'>";
  h += "<label>Display drehen</label><select name='rotation'>";
  const uint8_t rotations[]={1,2,3,0};
  const char* rotationLabels[]={"0° · Querformat (Standard)","90° · Hochformat","180° · Querformat gedreht","270° · Hochformat gedreht"};
  for(int i=0;i<4;++i) h += "<option value='"+String(rotations[i])+"'"+(displayRotation==rotations[i]?" selected":"")+">"+rotationLabels[i]+"</option>";
  h += "</select><small>Eine Änderung der Ausrichtung startet das Board neu.</small>";
  h += "<label><input type='checkbox' name='inverted' value='1'"+String(displayInverted?" checked":"")+">Display-Farben invertieren</label>";
  h += "<label><input type='checkbox' name='swaprb' value='1'"+String(swapRedBlue?" checked":"")+">Rot und Blau tauschen (RGB/BGR)</label>";
  h += "<small>Diese Optionen korrigieren die Farbansteuerung deines Panels. Bei hellem Hintergrund zuerst die Invertierung umschalten. Bei blauen statt orangen Akzenten Rot/Blau tauschen. Speichern übernimmt die Farbkorrektur sofort.</small></fieldset>";
  h += F("<fieldset><legend>WLAN</legend><small>Leer lassen, um das gespeicherte WLAN beizubehalten. Bei Änderungen startet das Board neu.</small><label>WLAN-Name (SSID, 2,4 GHz)</label><input name='ssid' maxlength='32' autocomplete='off'><label>WLAN-Passwort</label><input type='password' name='wifi' maxlength='63' autocomplete='new-password'><small>Bei neuer SSID gilt das eingegebene Passwort; leer bedeutet offenes WLAN. Bei gleicher SSID behält ein leeres Feld das bisherige Passwort.</small>");
  h += "<label><input type='checkbox' name='setupap' value='1'"+String(setupAPEnabled?" checked":"")+">Einrichtungs-WLAN zulassen</label><small>Ausgeschaltet bleibt das Einrichtungs-WLAN auch bei Verbindungsproblemen aus. Das Webinterface bleibt über dein Heimnetz erreichbar. Eine Änderung startet das Board neu.</small><small>Einrichtungs-WLAN: "+String(apRunning?"aktiv":"aus")+"</small></fieldset><button>Speichern</button></form>";
  h += "<form method='post' action='/startpage'><input type='hidden' name='csrf' value='"+csrf+"'><fieldset><legend>News + Sport · Übersicht</legend><small>Die Übersicht kombiniert je einen Ligaabschnitt mit vier Ergebnissen für NHL, DEL, DEL2, Bundesliga, NFL und NBA mit zwei unabhängigen News-Laufzeilen. Jeder Ligaabschnitt hat sein Ligawappen als Hintergrund. Vier Ergebnisse pro Liga stehen gleichzeitig im Bild; weitere Ergebnisse wechseln alle acht Sekunden.</small><label>Startseite nach dem Einschalten</label><select name='startpage'>";
  const char* pageNames[]={"News","News + Sport · Übersicht","Liga · NHL","Liga · DEL","Liga · DEL2","Liga · Bundesliga","Liga · NFL","Liga · NBA","Podcasts","Hauptseite","Meine Teams","Amiga 500"};
  for(int order=0;order<DisplayPages::Count;++order){int i=order==0?DisplayPages::Home:order<=DisplayPages::Home?order-1:order;h += "<option value='"+String(i)+"'"+(storedStartPage()==i?" selected":"")+">"+pageNames[i]+"</option>";}
  h += "</select><button>Startseite speichern</button></fieldset></form>";
  h += "<form method='post' action='/page'><input type='hidden' name='csrf' value='"+csrf+"'><button name='view' value='favorites'>Display: Meine Teams</button> <button name='view' value='home'>Display: Hauptseite</button> <button name='view' value='news'>Display: News</button> <button name='view' value='dashboard'>Display: News + Sport</button></form>";
  h += "<form method='post' action='/page'><input type='hidden' name='csrf' value='"+csrf+"'><fieldset><legend>Ligen · Ergebnisse und Tabellen</legend><small>Ligaseiten zeigen acht Ergebnisplätze gleichzeitig; längere Listen blättern alle acht Sekunden weiter. Aktive Liga und Übersicht: Ergebnisse etwa alle 60 s, Tabellen alle 5 min; Hintergrundligen etwa alle 3 min. Letzte Ergebnisse und nächste Spiele im Zeitfenster, kein Saisonarchiv.</small>";
  for(int l=0;l<6;++l){h += "<button name='view' value='"+String(Leagues::slugs[l])+"'>"+Leagues::names[l]+"</button> ";if(leagueStates){xSemaphoreTake(guard,portMAX_DELAY);const auto&state=leagueStates[l];h += "<small>"+String(Leagues::names[l])+": "+String(state.gameCount)+" Spiele / "+String(state.rowCount)+" Teams · "+(state.gamesError||state.tableError?String("Abruffehler, alte Daten behalten"):String(state.gamesUpdated?"Abruf OK":"Warte auf Abruf"))+"</small>";xSemaphoreGive(guard);}}
  h += "</fieldset></form>";
  h += podcastWebSection();
  h += "<form method='post' action='/color-test'><input type='hidden' name='csrf' value='"+csrf+"'><button name='mode' value='start'>Display-Farbtest anzeigen</button> <button name='mode' value='stop'>Zurück zum Newsticker</button><small>Der Farbtest pausiert die Anzeige. Prüfe am Display Rot, Grün, Blau, Weiß und Schwarz und korrigiere oben die Panel-Einstellungen. Die Weboberfläche bleibt bedienbar.</small></form>";
  h += "<form method='post' action='/password'><input type='hidden' name='csrf' value='"+csrf+"'><fieldset><legend>Admin-Passwort ändern</legend><small>8–32 Zeichen ohne Leerzeichen: Buchstaben A–Z, Ziffern und ASCII-Sonderzeichen. Das neue Passwort gilt auch für das Setup-WLAN. Danach startet das Board neu.</small><label>Aktuelles Admin-Passwort</label><input type='password' name='current' required maxlength='32' autocomplete='current-password'><label>Neues Admin-Passwort</label><input type='password' name='new' required minlength='8' maxlength='32' autocomplete='new-password'><label>Neues Passwort bestätigen</label><input type='password' name='confirm' required minlength='8' maxlength='32' autocomplete='new-password'><button>Passwort ändern</button></fieldset></form>";
  h += "<form method='post' action='/refresh'><input type='hidden' name='csrf' value='"+csrf+"'><button>Jetzt aktualisieren</button></form><p><small>Nur im eigenen Netzwerk verwenden. Anmeldung: admin. Das Gerätepasswort erscheint beim Start auf dem Display und im seriellen Monitor. HTTPS-Feeds werden verschlüsselt abgerufen, ihre Serverzertifikate werden in dieser Version nicht geprüft.</small></p></html>";
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("X-Content-Type-Options", "nosniff");
  server.sendHeader("Content-Security-Policy", "default-src 'none'; style-src 'unsafe-inline'; form-action 'self'; frame-ancestors 'none'");
  server.send(200,"text/html; charset=utf-8",h);
}
void sendDiagnostics() {
  if(!authenticated())return;
  String text="Firmware: CROWPANEL-P4-9-V12-HD21.2\nReset-Grund: "+String(resetName(bootResetReason))+" ("+String(bootResetReason)+")\n";
  if(previousTrace.magic==TRACE_MAGIC) {
    text+="Vorherige Seite: "+String(pageName(previousTrace.page))+"\nVorheriger Abruf: "+stageName(previousTrace.stage)+"\nVorherige Laufzeit: "+String(previousTrace.uptime)+" s\nVorheriger freier Speicher: "+String(previousTrace.heap)+" Byte\n";
  } else text+="Vorheriger Zustand: nicht verfuegbar (z.B. nach Stromausfall oder Erstinstallation)\n";
  if(previousAllocation.magic==ALLOC_MAGIC)text+="Vorherige fehlgeschlagene Speicheranforderung: "+String(previousAllocation.bytes)+" Byte (Caps "+String(previousAllocation.caps)+")\n";
  else text+="Vorherige fehlgeschlagene Speicheranforderung: nicht aufgezeichnet\n";
  text+="Aktuelle Seite: "+String(pageName(activePage))+"\nAbruf: "+stageName(workerStage.load())+"\n";
  text+="Heap frei: "+String(ESP.getFreeHeap())+" Byte\nHeap Minimum: "+String(ESP.getMinFreeHeap())+" Byte\nGroesster freier Block: "+String(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT))+" Byte\n";
  text+="Loop-Stack minimale Reserve: "+String(uxTaskGetStackHighWaterMark(nullptr))+" Byte\nNetzwerk-Stack minimale Reserve: "+String(feedTaskHandle?uxTaskGetStackHighWaterMark(feedTaskHandle):0)+" Byte\n";
  text+=podcastDiagnosticText();
  text+="Abrufe wegen Speicherreserve ausgelassen: "+String(lowMemorySkips.load())+"\nLaufzeit: "+String(millis()/1000)+" s\n";
  server.sendHeader("Cache-Control","no-store");server.send(200,"text/plain; charset=utf-8",text);
}
void redirectHome() { server.sendHeader("Location", "/"); server.send(303,"text/plain", "Gespeichert"); }
void saveSettings() {
  if (!validPost()) return;
  FeedSetting next[MAX_FEEDS];
  for (int i=0; i<MAX_FEEDS; ++i) {
    next[i]={server.arg("n"+String(i)),server.arg("u"+String(i))};
    next[i].name.trim(); next[i].url.trim();
    if (next[i].name.length()>32 || next[i].url.length()>400 ||
       (next[i].name.isEmpty()!=next[i].url.isEmpty()) ||
       (!next[i].url.isEmpty() && !(next[i].url.startsWith("https://") || next[i].url.startsWith("http://")))) {
      server.send(400,"text/plain; charset=utf-8","Bitte je Quelle Name und HTTP(S)-Feedadresse eintragen oder beide Felder leeren."); return;
    }
  }
  long period=server.arg("interval").toInt(), speed=server.arg("speed").toInt();
  String rotationValue=server.arg("rotation");
  if(rotationValue.length()!=1 || rotationValue[0]<'0' || rotationValue[0]>'3') {
    server.send(400,"text/plain; charset=utf-8","Bitte eine gültige Display-Ausrichtung auswählen."); return;
  }
  uint8_t rotation=rotationValue[0]-'0';
  bool needsRestart=rotation!=displayRotation;
  String ssid=server.arg("ssid"), pass=server.arg("wifi");
  bool enableSetupAP=server.arg("setupap")=="1";
  if (period<60 || period>3600 || speed<1 || speed>5 || ssid.length()>32 || pass.length()>63 || (!pass.isEmpty() && pass.length()<8)) {
    server.send(400,"text/plain; charset=utf-8","Intervall, Geschwindigkeit oder WLAN-Daten ungültig (Passwort leer oder 8–63 Zeichen)."); return;
  }
  if(!enableSetupAP && wifiSSID.isEmpty() && ssid.isEmpty()) {
    server.send(400,"text/plain; charset=utf-8","Bitte zuerst die WLAN-Zugangsdaten eintragen, bevor du das Einrichtungs-WLAN abschaltest."); return;
  }
  if(enableSetupAP!=setupAPEnabled) {
    if(prefs.putBool("setupap",enableSetupAP)!=1) {
      server.send(500,"text/plain; charset=utf-8","Einrichtungs-WLAN konnte nicht gespeichert werden."); return;
    }
    setupAPEnabled=enableSetupAP;needsRestart=true;
  }
  xSemaphoreTake(guard, portMAX_DELAY);
  for (int i=0; i<MAX_FEEDS; ++i) {
    if (feeds[i].url!=next[i].url || feeds[i].name!=next[i].name) results[i]=FeedResult();
    feeds[i]=next[i];
  }
  intervalSeconds=period; ++generation; ++requestSerial;
  xSemaphoreGive(guard);
  stepPixels=speed;
  displayInverted=server.arg("inverted")=="1";
  swapRedBlue=server.arg("swaprb")=="1";
  for (int i=0; i<MAX_FEEDS; ++i) {
    prefs.putString(("n"+String(i)).c_str(),next[i].name);
    prefs.putString(("u"+String(i)).c_str(),next[i].url);
  }
  prefs.putBool("saved",true); prefs.putUInt("interval",period); prefs.putUChar("speed",speed);
  prefs.putUChar("rotation",rotation);
  prefs.putBool("inverted",displayInverted); prefs.putBool("swaprb",swapRedBlue);
  applyDisplayColors();
  if (!ssid.isEmpty()) {
    if (ssid!=wifiSSID || !pass.isEmpty()) {
      if (ssid!=wifiSSID || !pass.isEmpty()) wifiPassword=pass;
      wifiSSID=ssid;
      prefs.putString("ssid",wifiSSID); prefs.putString("wifi",wifiPassword);
      needsRestart=true;
    }
  }
  if(needsRestart) {
    sendWebNotice("Gespeichert. Das Board startet neu und übernimmt die Display-Ausrichtung und WLAN-Einstellungen. Die Webadresse steht danach auf dem Display.","Weboberfläche wieder öffnen");
    restartAt=millis()+2500; return;
  }
  redirectHome();
}

void changePassword() {
  if(!validPost()) return;
  if(server.arg("current")!=adminPassword) {
    server.send(403,"text/plain; charset=utf-8","Das aktuelle Admin-Passwort stimmt nicht."); return;
  }
  String next=server.arg("new");
  bool valid=next.length()>=8 && next.length()<=32;
  for(size_t i=0;i<next.length();++i) if((uint8_t)next[i]<33 || (uint8_t)next[i]>126) valid=false;
  if(!valid || next!=server.arg("confirm")) {
    server.send(400,"text/plain; charset=utf-8","Bitte ein Passwort mit 8–32 druckbaren ASCII-Zeichen ohne Leerzeichen zweimal identisch eingeben."); return;
  }
  if(prefs.putString("admin",next)!=next.length()) {
    server.send(500,"text/plain; charset=utf-8","Passwort konnte nicht gespeichert werden. Bitte erneut versuchen."); return;
  }
  // Keep the current session valid until the response is delivered; reboot then
  // loads the new password for both Basic Auth and the setup access point.
  server.sendHeader("Cache-Control","no-store");
  sendWebNotice("Admin-Passwort gespeichert. Das Board startet neu. Bitte danach als admin mit dem neuen Passwort anmelden. Im Setup-WLAN gilt ebenfalls das neue Passwort; gegebenenfalls das gespeicherte WLAN auf deinem Gerät entfernen.","Mit neuem Passwort anmelden");
  restartAt=millis()+2500;
}

// HTTPClient handles chunked encoding. Parse bytes as they arrive; no full XML in RAM.
class ParserStream : public Stream {
  FeedParser parser;
  uint32_t bytes=0, started=millis();
public:
  bool limited=false;
  explicit ParserStream(FeedResult& r) : parser([&r](const std::string& text){
    if (r.count<PER_FEED) r.title[r.count++]=String(text.c_str());
  }) {}
  size_t write(uint8_t c) override {
    if (++bytes>512*1024 || millis()-started>30000) { limited=true; return 0; }
    parser.put(char(c)); if((bytes&2047)==0)vTaskDelay(1); return 1;
  }
  size_t write(const uint8_t* b,size_t n) override {
    for (size_t i=0;i<n;++i) if (!write(b[i])) return i;
    return n;
  }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  void flush() override {}
};
void fetchFeed(const String& url, FeedResult& result) {
  NetworkGate::Lease network;if(!network.held){result.status="Netzwerk beschaeftigt";return;}
  CooperativeClient<WiFiClient,NetworkScheduler> plain(45000);
  CooperativeClient<WiFiClientSecure,NetworkScheduler> secure(45000);
  // Arbitrary user-selected HTTPS feeds. See documented certificate limitation.
  secure.setInsecure(); secure.setHandshakeTimeout(10);
  HTTPClient http;
  http.setConnectTimeout(7000); http.setTimeout(7000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS); http.setRedirectLimit(3);
  http.setUserAgent("CrowPanelP4-NewsTicker/1.0");
  bool ok=url.startsWith("https://")?http.begin(secure,url):http.begin(plain,url);
  if (!ok) { result.status="Adresse nicht erreichbar"; return; }
  http.addHeader("Accept-Encoding","identity");
  int code=http.GET();
  if (code!=HTTP_CODE_OK) { result.status="Abruf fehlgeschlagen: "+String(code); http.end(); return; }
  ParserStream sink(result);
  int n=http.writeToStream(&sink);
  http.end();
  if (n<0 && !sink.limited) { result.count=0; result.status="Verbindung beim Lesen abgebrochen"; return; }
  if (!result.count) { result.status="Keine Titel gefunden (UTF-8 RSS/Atom erwartet)"; return; }
  result.updated=millis();
  result.status=String(result.count)+" Meldungen"+(sink.limited?" (Feed gekürzt)":" · OK");
}
void feedWorker(void*) {
  uint32_t lastRun=0, lastRequest=0;
  for (;;) {
    if(amigaInstalling.load()||NetworkGate::audioUrgent.load()){vTaskDelay(pdMS_TO_TICKS(100));continue;}
    uint32_t request, period;
    xSemaphoreTake(guard,portMAX_DELAY); request=requestSerial; period=intervalSeconds; xSemaphoreGive(guard);
    if (WiFi.status()==WL_CONNECTED && (request!=lastRequest || millis()-lastRun>=period*1000UL)) {
      lastRequest=request; lastRun=millis();
      for (int i=0;i<MAX_FEEDS;++i) {
        if(amigaInstalling.load())break;
        while(NetworkGate::audioUrgent.load())vTaskDelay(pdMS_TO_TICKS(100));
        String url; uint32_t rev;
        xSemaphoreTake(guard,portMAX_DELAY); url=feeds[i].url; rev=generation; xSemaphoreGive(guard);
        if (url.isEmpty()) continue;
        FeedResult next; workerStage=1; fetchFeed(url,next);workerStage=0;
        xSemaphoreTake(guard,portMAX_DELAY);
        if (generation==rev) {
          if (next.count) results[i]=next;
          else results[i].status=next.status+(results[i].count?" · alte Meldungen":"");
        }
        xSemaphoreGive(guard);
        vTaskDelay(pdMS_TO_TICKS(50));
      }
    }
    if(!pollFavoritesWorker())pollLeagueWorker();
    vTaskDelay(pdMS_TO_TICKS(250));
  }
}

// One bounded byte consumer shared by HTTPClient's identity/chunked transfers.
class SportsHttpSink:public Stream {
  std::function<void(char)> consume;
  uint32_t bytes=0,started=millis();
public:
  bool limited=false;
  explicit SportsHttpSink(std::function<void(char)> callback):consume(callback){}
  size_t write(uint8_t c)override {if(++bytes>3*1024*1024UL || millis()-started>50000){limited=true;return 0;}consume(char(c));if((bytes&2047)==0)vTaskDelay(1);return 1;}
  size_t write(const uint8_t* b,size_t n)override {for(size_t i=0;i<n;++i)if(!write(b[i]))return i;return n;}
  int available()override{return 0;}int read()override{return -1;}int peek()override{return -1;}void flush()override{}
};
bool sportsHttp(const String& url,std::function<void(char)> consume) {
  if(amigaInstalling.load())return false;
  NetworkGate::Lease network;if(!network.held)return false;
  if(ESP.getFreeHeap()<100*1024 || heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)<48*1024) {++lowMemorySkips;return false;}
  CooperativeClient<WiFiClientSecure,NetworkScheduler> client(65000);client.setInsecure();client.setHandshakeTimeout(10);
  HTTPClient http;http.setConnectTimeout(6000);http.setTimeout(6000);http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);http.setRedirectLimit(3);
  http.setUserAgent("Mozilla/5.0");
  if(!http.begin(client,url))return false;
  http.addHeader("Accept-Encoding","identity");
  if(http.GET()!=200){http.end();return false;}
  SportsHttpSink sink(consume);int n=http.writeToStream(&sink);http.end();return n>=0&&!sink.limited;
}
void smallText(int x,int y,String text,uint16_t color=WHITE) {
  Hud::fitText(tft,x,y,tft.width()-x-32,asciiText(text).c_str(),color);
}
#include "LeagueRuntime.h"
#include "FavoritesRuntime.h"

void showCredentials() {
  Hud::base(tft);
  smallText(32,132,"SYSTEM // EINRICHTUNG",ACCENT);
  smallText(32,178,"WEB-ANMELDUNG: admin");
  smallText(32,222,"PASSWORT: "+adminPassword.substring(0,16));
  if(adminPassword.length()>16)smallText(152,254,adminPassword.substring(16));
  if(apRunning){
    smallText(32,310,"MIT DIESEM WLAN VERBINDEN",Hud::MUTED);
    smallText(32,348,apName,ACCENT);
    smallText(32,386,"WLAN-Passwort = Passwort oben");
    smallText(32,436,"BROWSER: http://192.168.4.1");
  }else{
    smallText(32,328,"WLAN WIRD VERBUNDEN ...",ACCENT);
    smallText(32,374,"Adresse erscheint unten.",Hud::MUTED);
  }
  smallText(32,tft.height()-50,WiFi.status()==WL_CONNECTED?"http://"+WiFi.localIP().toString():"Warte auf WLAN ...",ACCENT);
}
struct NewsLane {String title,source;int feed=-1;int32_t scrollX=0;};
NewsLane newsLanes[4];
int nextFeed=0;uint8_t feedPosition[MAX_FEEDS]={0};
uint32_t selectedGeneration=0;
void chooseHeadline(uint8_t row){
  auto& lane=newsLanes[row];char channel[8]="--/--";int total=0;
  xSemaphoreTake(guard,portMAX_DELAY);
  if(selectedGeneration!=generation){memset(feedPosition,0,sizeof(feedPosition));selectedGeneration=generation;}
  uint8_t counts[MAX_FEEDS];bool enabled[MAX_FEEDS];
  for(int i=0;i<MAX_FEEDS;++i){counts[i]=results[i].count;enabled[i]=!feeds[i].url.isEmpty();total+=counts[i];}
  uint32_t excluded=0;int lanes=activePage==DisplayPages::Dashboard?2:4;
  for(int i=0;i<lanes;++i)if(i!=row&&newsLanes[i].feed>=0)excluded|=1UL<<newsLanes[i].feed;
  int selected=NewsSelection::chooseMask(counts,enabled,nextFeed,excluded);
  lane.feed=selected;
  if(selected>=0){
    int position=feedPosition[selected]%results[selected].count;
    feedPosition[selected]=(position+1)%results[selected].count;
    lane.title=asciiText(results[selected].title[position]);lane.source=asciiText(feeds[selected].name);
    snprintf(channel,sizeof(channel),"%02d/%02d",position+1,results[selected].count);nextFeed=(selected+1)%MAX_FEEDS;
  }else{
    lane.source="FEED "+String(row+1)+" // WARTE";
    lane.title=WiFi.status()==WL_CONNECTED?"Warte auf weitere Nachrichtenquelle - Feedstatus im Webinterface pruefen":"Kein WLAN - Verbindung im Webinterface pruefen";
  }
  xSemaphoreGive(guard);
  lane.scrollX=activePage==DisplayPages::Dashboard?DashboardView::tickerWidth(tft.width()):tft.width()-64;
  if(activePage==DisplayPages::Dashboard){DashboardView::newsSource(tft,row,lane.source.c_str());return;}
  if(EsperView::active(tft)){lane.scrollX=0;EsperView::newsTile(tft,row,lane.source.c_str(),lane.title.c_str(),channel);return;}
  FourNewsView::header(tft,row,lane.source.c_str(),channel);
  uint32_t active=0;for(auto&item:newsLanes)if(item.feed>=0)active|=1UL<<item.feed;
  String count=String(total)+" MELDUNGEN";FourNewsView::meta(tft,active,count.c_str());
}
void resetNews(){
  for(auto&lane:newsLanes)lane.feed=-1;
  if(EsperView::active(tft))EsperView::newsBegin(tft);else FourNewsView::begin(tft);
  for(uint8_t row=0;row<4;++row)chooseHeadline(row);
  if(EsperView::active(tft))for(uint8_t row=0;row<4;++row)newsLanes[row].scrollX=-int32_t(row)*(EsperView::NewsDwell/4);  // Kacheln zeitversetzt wechseln
}
#include "DashboardRuntime.h"
#include "PodcastApp.h"
void stopPodcastForAmiga(){PodcastRuntime::enqueue(Podcasts::Action::Stop);delay(30);}
void enqueueGoalSound(uint8_t kind){if(!amigaInstalling.load())PodcastRuntime::enqueue(Podcasts::Action::Goal,kind);}

void setup() {
  Serial.begin(115200);
  beginDiagnostics();
  pinMode(PAGE_BUTTON_PIN,INPUT_PULLUP);
  guard=xSemaphoreCreateMutex();
  if(!guard){Serial.println("Nicht genug RAM");for(;;)delay(1000);}
  if(!psramFound()){Serial.println("PSRAM aktivieren: ESP32P4 Dev Module / PSRAM Enabled");for(;;)delay(1000);}
  if(!tft.begin()){Serial.println("Displayinitialisierung fehlgeschlagen");for(;;)delay(1000);}
  if(!NetworkGate::begin()){Serial.println("Kein Netzwerkmutex");for(;;)delay(1000);}
  loadSettings();
  tft.setRotation(displayRotation);
  applyDisplayColors();
  touchReady=touch.begin();
  initPodcasts();
  tickerCanvas=new GFXcanvas16(tft.width()-64,Hud::TICKER_HEIGHT);
  if(!tickerCanvas || !tickerCanvas->getBuffer()) { Serial.println("Nicht genug Display-RAM"); for(;;) delay(1000); }
  apName="NewsTicker-P4-"+String((uint32_t)(ESP.getEfuseMac()&0xffff),HEX);
  Hud::base(tft);
  smallText(32,180,"CROWPANEL P4 // 9 ZOLL",ACCENT);
  smallText(32,220,"WLAN-COPROZESSOR STARTET ...",WHITE);
  tft.flush();
  // CrowPanel 9.0 V1.2: SDIO CLK/CMD/D0-D3 and C6 reset, per vendor sample.
  if(!WiFi.setPins(18,19,17,16,15,14,32))Serial.println("C6 SDIO-Konfiguration fehlgeschlagen");
  WiFi.persistent(false); WiFi.mode(WIFI_STA); WiFi.setAutoReconnect(true);
  Serial.printf("Web-Benutzer: admin\nGeraetepasswort: %s\n",adminPassword.c_str());
  if (wifiSSID.isEmpty()) startAP(); else WiFi.begin(wifiSSID.c_str(),wifiPassword.c_str());
  credentialsUntil=millis()+60000; showCredentials();tft.flush();
  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3","pool.ntp.org","time.cloudflare.com");
  server.on("/color-test",HTTP_POST,[]{
    if(!validPost()) return;
    colorTestActive=server.arg("mode")!="stop"; colorTestNeedsRedraw=true; redirectHome();
  });
  server.on("/diagnostics",HTTP_GET,sendDiagnostics);
  server.on("/amiga-install",HTTP_POST,AmigaInstall::finish,AmigaInstall::upload);
  server.on("/startpage",HTTP_POST,[]{
    if(!validPost())return;String start=server.arg("startpage");
    bool digits=start.length()>0&&start.length()<=2;for(size_t n=0;n<start.length();++n)digits&=start[n]>='0'&&start[n]<='9';
    if(!digits||start.toInt()>=DisplayPages::Count){server.send(400,"text/plain","Bitte eine gueltige Startseite auswaehlen.");return;}
    if(prefs.putUChar("startpage",start.toInt())!=1){server.send(500,"text/plain","Startseite konnte nicht gespeichert werden.");return;}redirectHome();
  });
  server.on("/page",HTTP_POST,[]{
    if(!validPost())return;
    String view=server.arg("view");
    int selected=-1;
    if(view=="amiga")selected=DisplayPages::Amiga;else if(view=="favorites")selected=DisplayPages::Favorites;else if(view=="home")selected=DisplayPages::Home;else if(view=="podcasts")selected=DisplayPages::Podcast;else if(view=="news")selected=0;else if(view=="dashboard")selected=DisplayPages::Dashboard;
    else for(int l=0;l<6;++l)if(view==Leagues::slugs[l])selected=DisplayPages::NHL+l;
    if(selected<0){server.send(400,"text/plain","Unbekannte Displayseite");return;}
    activePage=selected;
    credentialsUntil=0;colorTestActive=false;pageDirty=true;redirectHome();
  });
  server.on("/theme",HTTP_POST,[]{
    if(!validPost())return;String value=server.arg("theme");
    if(value.length()!=1||value[0]<'0'||value[0]>='0'+DisplayTheme::Count){server.send(400,"text/plain","Bitte ein gueltiges Theme waehlen.");return;}
    uint8_t id=value[0]-'0';if(prefs.putUChar("theme",id)!=1){server.send(500,"text/plain","Theme konnte nicht gespeichert werden.");return;}
    Hud::applyTheme(id);pageDirty=true;podcastDirty=true;colorTestNeedsRedraw=true;redirectHome();
  });
  server.on("/password",HTTP_POST,changePassword);
  server.on("/",HTTP_GET,sendPage); server.on("/save",HTTP_POST,saveSettings);
  server.on("/refresh",HTTP_POST,[]{ if(!validPost()) return; xSemaphoreTake(guard,portMAX_DELAY); ++requestSerial; ++leagueRefresh; xSemaphoreGive(guard); redirectHome(); });
  registerPodcastRoutes();
  server.onNotFound([]{server.send(404,"text/plain","Nicht gefunden");}); server.begin();
  initLeagues();initFavorites();
  if (xTaskCreate(feedWorker,"rss",20480,nullptr,1,&feedTaskHandle)!=pdPASS) {
    Serial.println("RSS-Task konnte nicht gestartet werden");
  }
}
void openDisplayPage(uint8_t page){activePage=DisplayPages::valid(page);credentialsUntil=0;colorTestActive=false;pageDirty=true;}
void pollPageSwitch() {
  static bool buttonLatch=false,touchLatch=false;
  static uint32_t buttonAt=0,touchAt=0,lastToggle=0;
  uint32_t now=millis();bool button=digitalRead(PAGE_BUTTON_PIN)==LOW;
  bool pressed=touchReady&&touch.touched();
  if(!button)buttonLatch=false;
  if(button&&!buttonAt)buttonAt=now;
  if(!button)buttonAt=0;
  if(button&&!buttonLatch&&now-buttonAt>=70&&now-lastToggle>=450){openDisplayPage(activePage==DisplayPages::Home?DisplayPages::News:DisplayPages::Home);buttonLatch=true;lastToggle=now;touchLatch=pressed;}
  if(!pressed){touchLatch=false;touchAt=0;}
  if(pressed&&!touchAt)touchAt=now;
  if(pressed&&!touchLatch&&now-touchAt>=70&&now-lastToggle>=300){
    auto point=touch.logical(displayRotation);
    bool credentials=wifiSSID.isEmpty()||int32_t(credentialsUntil-now)>0;
    int destination=HomeView::destination(colorTestActive?uint8_t(DisplayPages::News):activePage,tft.width(),tft.height(),point.x,point.y);
    if(credentials)openDisplayPage(DisplayPages::Home);
    else if(destination>=0)openDisplayPage(destination);
    else if(!colorTestActive&&activePage==DisplayPages::Amiga&&point.x>=32&&point.x<tft.width()-32&&point.y>=310&&point.y<384){if(!launchAmiga())pageDirty=true;}
    else if(!colorTestActive&&activePage==DisplayPages::Podcast){int hit=PodcastView::hit(tft.width(),tft.height(),point.x,point.y);if(hit>=0)podcastAction(hit);}
    touchLatch=true;lastToggle=now;
  }
}
void drawHomePage(uint32_t now){
 static uint32_t last=0;static char drawnClock[10]="";static String drawnAddress;static bool drawnOnline=false;
 bool full=pageDirty;if(!full&&uint32_t(now-last)<1000)return;last=now;pageDirty=false;
 struct tm local;char clock[10]="--:--";time_t epoch=time(nullptr);if(epoch>1700000000&&localtime_r(&epoch,&local))strftime(clock,sizeof(clock),"%H:%M",&local);
 bool online=WiFi.status()==WL_CONNECTED;String address="WEB // "+(online?WiFi.localIP().toString():String("192.168.4.1"));
 if(full)HomeView::draw(tft,clock,address.c_str(),online);
 else{if(strcmp(clock,drawnClock))Hud::clock(tft,clock);if(online!=drawnOnline||address!=drawnAddress)HomeView::connection(tft,address.c_str(),online);}
 snprintf(drawnClock,sizeof(drawnClock),"%s",clock);drawnAddress=address;drawnOnline=online;
}

void showColorTest() {
  Hud::base(tft);smallText(32,132,"DISPLAY // FARBTEST",ACCENT);
  smallText(32,172,"PRUEFE DIE FARBFLAECHEN",Hud::MUTED);
  int w=(tft.width()-88)/3;const uint16_t colors[]={0xf800,0x07e0,0x001f};
  const char* labels[]={"ROT","GRUEN","BLAU"};
  for(int i=0;i<3;++i){int x=32+i*(w+12);tft.fillRect(x,230,w,100,colors[i]);smallText(x,340,labels[i]);}
  int half=(tft.width()-64)/2;tft.fillRect(32,394,half,64,0xffff);tft.fillRect(32+half,394,half,64,0x0000);
  smallText(44,412,"WEISS",0x0000);smallText(44+half,412,"SCHWARZ",0xffff);
  smallText(32,tft.height()-40,"HAUPTSEITE OBEN / WEB",ACCENT);
}
void loop() {
  tft.flush();
  server.handleClient();
  uint32_t now=millis();
  if (restartAt && (int32_t)(now-restartAt)>=0) ESP.restart();
  static uint32_t lostSince=0,lastReconnect=0,lastSecond=0,lastFrame=0;
  static bool connectedBefore=false,credentialsShown=true;
  bool connected=WiFi.status()==WL_CONNECTED;
  if (connected) {
    lostSince=0;
    if (!connectedBefore) {
      Serial.println("Web: http://"+WiFi.localIP().toString());
      xSemaphoreTake(guard,portMAX_DELAY); ++requestSerial; ++leagueRefresh; xSemaphoreGive(guard);
    }
  } else {
    if (!lostSince) lostSince=now;
    if (now-lostSince>30000) startAP();
    if (!wifiSSID.isEmpty() && now-lastReconnect>30000) { WiFi.reconnect(); lastReconnect=now; }
  }
  connectedBefore=connected;
  pollPageSwitch();
  tickDiagnostics();
  if(colorTestActive) {
    if(colorTestNeedsRedraw) { showColorTest(); colorTestNeedsRedraw=false; }
    credentialsShown=true;pageDirty=true; delay(2); return;
  }
  bool credentials=wifiSSID.isEmpty() || (int32_t)(credentialsUntil-now)>0;
  if (credentials) {
    if(now-lastSecond>=1000) { showCredentials(); lastSecond=now; }
    credentialsShown=true;pageDirty=true; delay(2); return;
  }
  favoriteFocus=activePage==DisplayPages::Favorites;
  leagueFocus=activePage>=DisplayPages::NHL&&activePage<=DisplayPages::NBA?activePage-DisplayPages::NHL:activePage==DisplayPages::Dashboard?254:255;
  if(activePage==DisplayPages::Amiga){drawAmigaPage();credentialsShown=true;delay(2);return;}
  if(activePage==DisplayPages::Favorites){drawFavoritesPage(now);credentialsShown=true;delay(2);return;}
  if(activePage==DisplayPages::Home){drawHomePage(now);credentialsShown=true;delay(2);return;}
  if(activePage==DisplayPages::Podcast){drawPodcastPage(now);credentialsShown=true;delay(2);return;}
  if(activePage>=DisplayPages::NHL&&activePage<=DisplayPages::NBA){drawLeaguePage();credentialsShown=true;delay(2);return;}
  if(activePage==DisplayPages::Dashboard){drawDashboard(now);credentialsShown=true;delay(2);return;}
  if (credentialsShown || pageDirty) { resetNews(); credentialsShown=false;pageDirty=false; }
  if (now-lastSecond>=1000) {
    lastSecond=now;
    for(uint8_t row=0;row<4;++row)if(newsLanes[row].feed<0)chooseHeadline(row);
    struct tm local; char clock[10]="--:--";
    time_t epoch=time(nullptr);
    if(epoch>1700000000 && localtime_r(&epoch,&local)) strftime(clock,sizeof(clock),"%H:%M",&local);
    String address="WEB // "+(connected?WiFi.localIP().toString():String("192.168.4.1"));
    Hud::status(tft,clock,address.c_str(),connected);
  }
  if (now-lastFrame>=30) {
    lastFrame=now;
    if(EsperView::active(tft)){
      // Esper: statische Kacheln; der Fortschrittsbalken zaehlt die Anzeigedauer, danach naechste Meldung
      for(uint8_t row=0;row<4;++row){
        auto&lane=newsLanes[row];int bar=EsperView::newsBarWidth(tft.width());
        EsperView::newsProgress(tft,row,int(int64_t(-lane.scrollX)*bar/EsperView::NewsDwell));
        lane.scrollX-=stepPixels*2;
        if(lane.scrollX<-EsperView::NewsDwell)chooseHeadline(row);
      }
      delay(1);return;
    }
    static_assert(FourNewsView::GlyphWidth==SmoothFont::fonts[1].advance,"News ticker font mismatch");
    DashboardView::TickerSurface canvas{tickerCanvas->getBuffer(),tft.width()-64,FourNewsView::TickerHeight};
    for(uint8_t row=0;row<4;++row){
      auto&lane=newsLanes[row];canvas.clear();auto window=TickerMotion::visible(lane.scrollX,lane.title.length(),canvas.width(),FourNewsView::GlyphWidth);
      if(Hud::dashboard())DashboardText::draw(canvas,lane.scrollX,DashboardText::centerY(0,canvas.height(),lane.title.c_str(),2),lane.title.c_str(),WHITE,2);else for(size_t i=0;i<window.count;++i){char glyph[]={lane.title[window.first+i],0};SmoothText::draw(canvas,window.x+int(i)*FourNewsView::GlyphWidth,0,glyph,WHITE,FourNewsView::FontSize);}
      tft.drawRGBBitmap(32,FourNewsView::tickerY(tft.height(),row),canvas.data,canvas.width(),canvas.height());
      int glyph=Hud::dashboard()?1:FourNewsView::GlyphWidth;size_t extent=Hud::dashboard()?DashboardText::width(lane.title.c_str(),2):lane.title.length();
      FourNewsView::progress(tft,row,TickerMotion::progress(lane.scrollX,extent,canvas.width(),tft.width()-48,glyph));
      lane.scrollX-=stepPixels*2;
      if(TickerMotion::finished(lane.scrollX,extent,glyph))chooseHeadline(row);
    }
  }
  delay(1);
}
