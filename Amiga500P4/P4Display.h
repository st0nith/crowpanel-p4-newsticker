#pragma once
#include <Adafruit_GFX.h>
#include <algorithm>
#include <cstring>
#include <esp_cache.h>
#include <esp_heap_caps.h>
#include "FrameFence.h"
#include <atomic>
#include <driver/gpio.h>
#include <esp_ldo_regulator.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_io.h>
#include "esp_lcd_ek79007.h"
#include "P4Geometry.h"
#include "RGB565Blit.h"
#if !CONFIG_IDF_TARGET_ESP32P4
#error "Dieses Projekt braucht ESP32P4 Dev Module, nicht ESP32 Dev Module."
#endif

// Draw into a private image; publish complete images to an inactive DSI buffer.
// A two-frame fence prevents reuse while DMA can still own the previous buffer.
class P4Display:public Adafruit_GFX {
  esp_ldo_channel_handle_t ldo=nullptr;
  esp_lcd_dsi_bus_handle_t bus=nullptr;
  esp_lcd_panel_io_handle_t io=nullptr;
  esp_lcd_panel_handle_t panel=nullptr;
  uint16_t* pixels=nullptr;
  uint16_t* scanout[2]{};
  std::atomic<uint32_t> frameSequence{0};FrameFence::Swap swap;bool dirty=false;
  static bool IRAM_ATTR frameComplete(esp_lcd_panel_handle_t,esp_lcd_dpi_panel_event_data_t*,void*ctx){static_cast<P4Display*>(ctx)->frameSequence.fetch_add(1,std::memory_order_relaxed);return false;}
  bool inverted=false,swapRB=false;
  uint16_t mapped(uint16_t c)const {
    if(swapRB)c=(c&0x07e0)|((c&0x001f)<<11)|((c>>11)&0x001f);
    return inverted?uint16_t(~c):c;
  }
public:
  P4Display():Adafruit_GFX(600,1024){}
  bool begin(){
    pinMode(31,OUTPUT);digitalWrite(31,LOW);
    esp_ldo_channel_config_t power={};power.chan_id=3;power.voltage_mv=2500;
    esp_err_t err=esp_ldo_acquire_channel(&power,&ldo);
    if(err!=ESP_OK)return report("LDO3",err);
    esp_lcd_dsi_bus_config_t bc={};bc.bus_id=0;bc.num_data_lanes=2;
    bc.phy_clk_src=MIPI_DSI_PHY_CLK_SRC_DEFAULT;bc.lane_bit_rate_mbps=1000;
    if((err=esp_lcd_new_dsi_bus(&bc,&bus))!=ESP_OK)return report("DSI",err);
    esp_lcd_dbi_io_config_t dc={};dc.virtual_channel=0;dc.lcd_cmd_bits=8;dc.lcd_param_bits=8;
    if((err=esp_lcd_new_panel_io_dbi(bus,&dc,&io))!=ESP_OK)return report("DBI",err);
    esp_lcd_dpi_panel_config_t dpi={};dpi.dpi_clk_src=MIPI_DSI_DPI_CLK_SRC_DEFAULT;
    dpi.dpi_clock_freq_mhz=51;dpi.virtual_channel=0;dpi.in_color_format=LCD_COLOR_FMT_RGB565;dpi.out_color_format=LCD_COLOR_FMT_RGB565;dpi.num_fbs=2;
    dpi.video_timing.h_size=1024;dpi.video_timing.v_size=600;
    dpi.video_timing.hsync_pulse_width=70;dpi.video_timing.hsync_back_porch=160;dpi.video_timing.hsync_front_porch=160;
    dpi.video_timing.vsync_pulse_width=10;dpi.video_timing.vsync_back_porch=23;dpi.video_timing.vsync_front_porch=21;
    esp_panel_lcd_vendor_config_t vendor={};vendor.mipi_config.dsi_bus=bus;
    vendor.mipi_config.dpi_config=&dpi;vendor.mipi_config.lane_num=2;
    esp_lcd_panel_dev_config_t config={};config.reset_gpio_num=GPIO_NUM_41;
    config.rgb_ele_order=LCD_RGB_ELEMENT_ORDER_RGB;config.bits_per_pixel=16;config.vendor_config=&vendor;
    if((err=esp_lcd_new_panel_ek79007(io,&config,&panel))!=ESP_OK)return report("EK79007",err);
    if((err=esp_lcd_panel_reset(panel))!=ESP_OK)return report("LCD Reset",err);
    if((err=esp_lcd_panel_init(panel))!=ESP_OK)return report("LCD Init",err);
    void* a=nullptr;void* b=nullptr;
    if((err=esp_lcd_dpi_panel_get_frame_buffer(panel,2,&a,&b))!=ESP_OK)return report("Framebuffer",err);
    scanout[0]=static_cast<uint16_t*>(a);scanout[1]=static_cast<uint16_t*>(b);
    esp_lcd_dpi_panel_event_callbacks_t callbacks{};callbacks.on_frame_buf_complete=frameComplete;
    if((err=esp_lcd_dpi_panel_register_event_callbacks(panel,&callbacks,this))!=ESP_OK)return report("Frame callback",err);
    pixels=static_cast<uint16_t*>(heap_caps_malloc(1024*600*2,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    if(!pixels)return report("PSRAM Zeichenpuffer",ESP_ERR_NO_MEM);
    std::fill(pixels,pixels+1024*600,0);
    digitalWrite(31,HIGH);return true;
  }
  bool report(const char* stage,esp_err_t err){Serial.printf("Display %s: %s\n",stage,esp_err_to_name(err));return false;}
  void setColorOptions(bool invert,bool swap){inverted=invert;swapRB=swap;}
  uint16_t getPixel(int16_t x,int16_t y)const {
    if(!pixels||x<0||y<0||x>=width()||y>=height())return 0;
    auto r=P4Geometry::physical(x,y,1,1,getRotation());return mapped(pixels[r.y*1024+r.x]);
  }
  void drawPixel(int16_t x,int16_t y,uint16_t c)override{
    if(!pixels||x<0||y<0||x>=width()||y>=height())return;
    auto r=P4Geometry::physical(x,y,1,1,getRotation());pixels[r.y*1024+r.x]=mapped(c);dirty=true;
  }
  void fillRect(int16_t x,int16_t y,int16_t w,int16_t h,uint16_t c)override{
    if(!pixels||w<=0||h<=0)return;
    int x0=std::max(0,int(x)),y0=std::max(0,int(y));
    int x1=std::min(int(width()),int(x)+w),y1=std::min(int(height()),int(y)+h);
    if(x1<=x0||y1<=y0)return;
    auto r=P4Geometry::physical(x0,y0,x1-x0,y1-y0,getRotation());c=mapped(c);
    for(int row=r.y;row<r.y+r.h;++row)std::fill(pixels+row*1024+r.x,pixels+row*1024+r.x+r.w,c);
    dirty=true;
  }
  void fillScreen(uint16_t c)override{fillRect(0,0,width(),height(),c);}
  void drawFastHLine(int16_t x,int16_t y,int16_t w,uint16_t c)override{fillRect(x,y,w,1,c);}
  void drawFastVLine(int16_t x,int16_t y,int16_t h,uint16_t c)override{fillRect(x,y,1,h,c);}
  void drawRGBBitmap(int16_t x,int16_t y,const uint16_t* data,int16_t w,int16_t h){
    auto area=RGB565Blit::draw(pixels,width(),height(),getRotation(),inverted,swapRB,x,y,data,w,h);
    if(area.w>0&&area.h>0)dirty=true;
  }
  void drawRGBBitmap(int16_t x,int16_t y,uint16_t* data,int16_t w,int16_t h){drawRGBBitmap(x,y,const_cast<const uint16_t*>(data),w,h);}
  void flush(){
    if(!pixels||!panel||!dirty||!swap.ready(frameSequence.load(std::memory_order_acquire)))return;
    auto*back=scanout[swap.back()];std::memcpy(back,pixels,1024*600*2);
    // The DPI driver writes this driver's framebuffer back to cache and queues its index.
    auto err=esp_lcd_panel_draw_bitmap(panel,0,0,1024,600,back);
    if(err==ESP_OK){dirty=false;swap.submitted(frameSequence.load(std::memory_order_acquire));}
    else report("Frame publish",err);
  }
};
