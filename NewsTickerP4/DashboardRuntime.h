#pragma once
void drawDashboard(uint32_t now){
 static uint32_t turnedAt=0,turn=0,lastCards=0,lastFrame=0,lastSecond=0;
 static uint32_t rendered[6]={};
 bool reset=pageDirty;
 if(reset){
  DashboardView::begin(tft);for(auto&lane:newsLanes)lane.feed=-1;
  chooseHeadline(0);chooseHeadline(1);turn=0;turnedAt=now;lastCards=0;pageDirty=false;
 }
 bool redraw=reset||now-lastCards>=5000;
 if(now-turnedAt>=8000){++turn;turnedAt=now;redraw=true;}
 for(int l=0;l<6;++l)if(rendered[l]!=leagueGeneration[l].load())redraw=true;
 if(redraw){
  bool offline=WiFi.status()!=WL_CONNECTED;
  for(int l=0;l<6;++l){
   DashboardView::Card card;
   if(leagueStates){xSemaphoreTake(guard,portMAX_DELAY);card=DashboardView::snapshot(leagueStates[l],turn);rendered[l]=leagueGeneration[l].load();xSemaphoreGive(guard);}
   else card.error=true;
   DashboardView::result(tft,l,card,now,offline);
  }
  lastCards=now;
 }
 if(reset||now-lastSecond>=1000){
  lastSecond=now;for(uint8_t row=0;row<2;++row)if(newsLanes[row].feed<0)chooseHeadline(row);
  time_t epoch=time(nullptr);struct tm local;char clock[10]="--:--";
  if(epoch>1700000000&&localtime_r(&epoch,&local))strftime(clock,sizeof(clock),"%H:%M",&local);Hud::clock(tft,clock);
 }
 if(tickerCanvas&&(reset||now-lastFrame>=30)){
  lastFrame=now;DashboardView::TickerSurface canvas{tickerCanvas->getBuffer(),DashboardView::tickerWidth(tft.width()),32};
  static_assert(SmoothFont::fonts[0].advance==12,"Dashboard ticker metrics changed");
  for(uint8_t row=0;row<2;++row){
   auto&lane=newsLanes[row];canvas.clear();auto window=TickerMotion::visible(lane.scrollX,lane.title.length(),canvas.width(),12);
   if(Hud::dashboard())DashboardText::draw(canvas,lane.scrollX,DashboardText::centerY(0,canvas.height(),lane.title.c_str(),1),lane.title.c_str(),Hud::TEXT,1);else for(size_t i=0;i<window.count;++i){char glyph[]={lane.title[window.first+i],0};SmoothText::draw(canvas,window.x+int(i)*12,2,glyph,Hud::TEXT,1);}
   tft.drawRGBBitmap(208,DashboardView::newsY(tft.height(),row)+2,canvas.data,canvas.width(),32);
   lane.scrollX-=stepPixels;
   if(TickerMotion::finished(lane.scrollX,Hud::dashboard()?DashboardText::width(lane.title.c_str()):lane.title.length(),Hud::dashboard()?1:12))chooseHeadline(row);
  }
 }
}
