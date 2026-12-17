// Blinky OLED Desk Companion - ESP32-S3 SuperMini
// Original implementation inspired by the idea of an expressive desk companion.
// Install Adafruit SSD1306 and Adafruit GFX in Arduino IDE.
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <time.h>

constexpr int SDA_PIN=8, SCL_PIN=9, TOUCH_PIN=4, BUZZER_PIN=5;
constexpr int W=128,H=64;
Adafruit_SSD1306 oled(W,H,&Wire,-1);
WebServer server(80);
Preferences prefs;
enum Page { FACE, CLOCK, FOCUS, PET };
Page page=FACE;
enum Mood { NEUTRAL,HAPPY,SLEEPY,SURPRISED,ANGRY,SAD,CURIOUS,LOVE,COUNT };
Mood mood=NEUTRAL;
const char* moods[]={"neutral","happy","sleepy","surprised","angry","sad","curious","love"};
unsigned long lastTouch=0,pressStart=0,lastBlink=0,blinkAt=0,moodUntil=0,lastRender=0,focusStart=0;
bool touchDown=false, focusRunning=false, beepEnabled=true;
int focusSeconds=25*60, petEnergy=80, petJoy=70, gaze=0;
bool wifiReady=false;
void chirp(int ms=45){if(beepEnabled){digitalWrite(BUZZER_PIN,HIGH);delay(ms);digitalWrite(BUZZER_PIN,LOW);}}
void setMood(Mood m,unsigned long duration=2500){mood=m;moodUntil=millis()+duration;}
void advancePage(){page=Page((int(page)+1)%4);chirp(20);}
void handleTap(){
  unsigned long now=millis();
  if(now-lastTouch<420){advancePage();lastTouch=0;return;}
  lastTouch=now;
  if(page==FACE){setMood(HAPPY);petJoy=min(100,petJoy+5);}
  else if(page==FOCUS){focusRunning=!focusRunning;focusStart=now;}
  else if(page==PET){petEnergy=min(100,petEnergy+8);petJoy=min(100,petJoy+5);setMood(HAPPY);}
  else setMood(CURIOUS);
  chirp();
}
void handleTouch(){
  bool down=digitalRead(TOUCH_PIN)==HIGH;
  if(down&&!touchDown)pressStart=millis();
  if(!down&&touchDown){
    unsigned long held=millis()-pressStart;
    if(held>900){advancePage();lastTouch=0;}
    else if(held>35)handleTap();
  }
  touchDown=down;
}
void eye(int x,int y,int width,int height){
  oled.fillRoundRect(x-width/2,y-height/2,width,height,min(width,height)/3,SSD1306_WHITE);
}
void face(){
  bool blink=millis()-blinkAt<110;
  int h=blink?3:31,w=23;
  if(mood==SLEEPY)h=8;
  if(mood==SURPRISED){h=38;w=26;}
  if(mood==ANGRY){h=20;}
  if(mood==HAPPY){h=17;}
  eye(40+gaze,30,w,h);eye(88+gaze,30,w,h);
  if(mood==LOVE){
    oled.fillCircle(40+gaze,29,5,SSD1306_BLACK);
    oled.fillCircle(88+gaze,29,5,SSD1306_BLACK);
  }
  if(mood==SAD){oled.drawLine(57,53,71,53,SSD1306_WHITE);}
  else if(mood==HAPPY){oled.drawRoundRect(53,47,22,10,5,SSD1306_WHITE);}
  else if(mood==SURPRISED){oled.drawCircle(64,52,5,SSD1306_WHITE);}
  else if(mood==ANGRY){oled.drawLine(27,8,50,15,SSD1306_WHITE);oled.drawLine(78,15,101,8,SSD1306_WHITE);}
}
void clockPage(){
  struct tm t;
  oled.setTextSize(1);oled.setCursor(8,5);oled.print("CLOCK");
  if(getLocalTime(&t,5)){
    char buf[24];strftime(buf,sizeof(buf),"%H:%M:%S",&t);
    oled.setTextSize(2);oled.setCursor(9,25);oled.print(buf);
    strftime(buf,sizeof(buf),"%d %b %Y",&t);
    oled.setTextSize(1);oled.setCursor(35,53);oled.print(buf);
  }else{oled.setCursor(8,29);oled.print("WiFi time pending");}
}
void focusPage(){
  if(focusRunning){
    unsigned long elapsed=(millis()-focusStart)/1000;
    if(elapsed>=unsigned(focusSeconds)){focusRunning=false;focusSeconds=25*60;chirp(160);setMood(SURPRISED);}
    else {focusSeconds-=elapsed;focusStart+=elapsed*1000;}
  }
  oled.setTextSize(1);oled.setCursor(3,3);oled.print("FOCUS 25 MIN");
  char buf[8];snprintf(buf,sizeof(buf),"%02d:%02d",focusSeconds/60,focusSeconds%60);
  oled.setTextSize(3);oled.setCursor(18,21);oled.print(buf);
  oled.setTextSize(1);oled.setCursor(7,55);oled.print(focusRunning?"Tap: pause":"Tap: start");
}
void petPage(){
  oled.setTextSize(1);oled.setCursor(5,5);oled.print("VIRTUAL PET");
  oled.setCursor(5,24);oled.print("Energy ");oled.print(petEnergy);oled.print("%");
  oled.drawRect(66,23,57,9,SSD1306_WHITE);oled.fillRect(68,25,petEnergy/2,5,SSD1306_WHITE);
  oled.setCursor(5,41);oled.print("Joy    ");oled.print(petJoy);oled.print("%");
  oled.drawRect(66,40,57,9,SSD1306_WHITE);oled.fillRect(68,42,petJoy/2,5,SSD1306_WHITE);
  oled.setCursor(5,55);oled.print("Tap to cheer!");
}
void render(){
  oled.clearDisplay();
  if(page==FACE)face();
  if(page==CLOCK)clockPage();
  if(page==FOCUS)focusPage();
  if(page==PET)petPage();
  oled.display();
}
void configureWeb(){
  server.on("/",HTTP_GET,[](){
    String s="<html><meta name='viewport' content='width=device-width,initial-scale=1'><style>body{background:#10151b;color:white;font:18px sans-serif;padding:22px}button,a{background:#334155;color:white;padding:12px;margin:6px;display:inline-block;border:0;border-radius:8px}</style><h1>Blinky Control</h1><p>ESP32-S3 OLED companion</p>";
    for(int i=0;i<COUNT;i++)s+="<a href='/mood?name="+String(moods[i])+"'>"+String(moods[i])+"</a>";
    s+="<p><a href='/page'>Next page</a> <a href='/focus'>Start/Pause focus</a></p><p>Configure Wi-Fi through firmware settings in Preferences or Serial commands.</p></html>";
    server.send(200,"text/html",s);
  });
  server.on("/mood",HTTP_GET,[](){String n=server.arg("name");for(int i=0;i<COUNT;i++)if(n==moods[i])setMood(Mood(i),10000);server.sendHeader("Location","/");server.send(303);});
  server.on("/page",HTTP_GET,[](){advancePage();server.sendHeader("Location","/");server.send(303);});
  server.on("/focus",HTTP_GET,[](){focusRunning=!focusRunning;focusStart=millis();server.sendHeader("Location","/");server.send(303);});
  server.begin();
}
void setup(){
  Serial.begin(115200);
  pinMode(TOUCH_PIN,INPUT);pinMode(BUZZER_PIN,OUTPUT);digitalWrite(BUZZER_PIN,LOW);
  Wire.begin(SDA_PIN,SCL_PIN);
  if(!oled.begin(SSD1306_SWITCHCAPVCC,0x3C)){Serial.println("SSD1306 not found; check 0x3C / wiring");while(true)delay(1000);}
  oled.clearDisplay();oled.setTextColor(SSD1306_WHITE);oled.setCursor(8,28);oled.print("BLINKY STARTING");oled.display();
  prefs.begin("blinky",true);
  String ssid=prefs.getString("ssid",""),password=prefs.getString("password","");
  prefs.end();
  if(ssid.length()){WiFi.mode(WIFI_STA);WiFi.begin(ssid.c_str(),password.c_str());unsigned long start=millis();while(WiFi.status()!=WL_CONNECTED&&millis()-start<5000)delay(100);}
  wifiReady=WiFi.status()==WL_CONNECTED;
  if(wifiReady){configTime(19800,0,"pool.ntp.org","time.google.com");Serial.println(WiFi.localIP());}
  else {WiFi.mode(WIFI_AP);WiFi.softAP("Blinky-Setup");Serial.println("AP: Blinky-Setup / http://192.168.4.1");}
  configureWeb();blinkAt=millis();lastBlink=millis();
}
void loop(){
  server.handleClient();handleTouch();
  unsigned long now=millis();
  if(mood!=NEUTRAL && (long)(now-moodUntil)>=0)mood=NEUTRAL;
  if(now-lastBlink>3300+((now/113)%1700)){blinkAt=now;lastBlink=now;gaze=int((now/101)%3)-1;}
  if(now-lastRender>=45){lastRender=now;render();}
  if(Serial.available()){
    String cmd=Serial.readStringUntil('\n');cmd.trim();
    if(cmd=="next")advancePage();
    else if(cmd=="tap")handleTap();
    else if(cmd.startsWith("mood ")){String n=cmd.substring(5);for(int i=0;i<COUNT;i++)if(n==moods[i])setMood(Mood(i),10000);}
    else if(cmd.startsWith("wifi ")){
      int split=cmd.indexOf(' ',5);
      if(split>5){prefs.begin("blinky",false);prefs.putString("ssid",cmd.substring(5,split));prefs.putString("password",cmd.substring(split+1));prefs.end();Serial.println("WiFi saved; reboot");}
    }
  }
}
