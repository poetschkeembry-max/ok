#include "LGFX_KNOMI.hpp"
#include <BluetoothSerial.h>
#include "button.h"

BluetoothSerial SerialBT;

// BUTTON CONFIG
#define BUTTON_PIN 35
int brightnessIndex = 0;
int brightnessSteps[5] = {40, 80, 140, 200, 255};

// ======== USER SETTINGS ========
const char* OBD_NAME = "OBDII";

const int MAX_SPEED_KMH = 200;
const int MAX_RPM       = 6200;
const int REDLINE_RPM   = 5500;
const int VTEC_RPM      = 3000;
const int MAX_COOLANT   = 135;

#define COL_SPEED  TFT_RED
#define COL_RPM    TFT_BLUE
#define COL_COOL   TFT_GREEN
#define COL_HOT    TFT_WHITE
#define COL_VTEC   TFT_RED
#define COL_WARN   TFT_ORANGE
#define COL_WHITE  TFT_WHITE

const int SPEED_TEXT_SIZE = 3;
const int RPM_TEXT_SIZE   = 2;
const int COOL_TEXT_SIZE  = 2;

const int CX = 120;
const int CY = 120;

const int SPEED_R = 105;
const int SPEED_W = 12;

const int RPM_R   = 75;
const int RPM_W   = 10;

const int ANGLE_START = -225;
const int ANGLE_END   = 45;

// Values
float dspeed = 0, drpm = 0, dtemp = 0, dvolt = 0;
float rawSpeed = 0, rawRPM = 0, rawECT = 0, rawVolt = 0;

float lastSpeed = 0, lastRPM = 0;
bool demoMode = false;

// ====== SMOOTHING ======
float smooth(float c, float t, float f = 0.12) {
  return c + (t - c) * f;
}

// ====== ANGLE MAP ======
float mapAngle(float v, float mn, float mx) {
  v = constrain(v, mn, mx);
  return ANGLE_START + (ANGLE_END - ANGLE_START) * ((v - mn) / float(mx - mn));
}

// ====== DRAW ARC ======
void drawArc(float a1, float a2, int r, int w, uint16_t col) {
  if (a2 < a1) { float t = a1; a1 = a2; a2 = t; }
  for (int a = a1; a <= a2; a++) {
    float rad = a * 0.0174533f;
    lcd.drawLine(CX + cos(rad)*(r-w), CY + sin(rad)*(r-w),
                 CX + cos(rad)*r,    CY + sin(rad)*r, col);
  }
}

// ====== ERASE ARC ======
void eraseArc(float oldVal, float newVal, int mn, int mx, int r, int w) {
  if (newVal >= oldVal) return;
  drawArc(mapAngle(newVal,mn,mx), mapAngle(oldVal,mn,mx), r, w, TFT_BLACK);
}

// ====== HONDA BOOT ======
void drawHondaLogo() {
  lcd.fillScreen(TFT_BLACK);
  lcd.setTextSize(4);
  for (int b=0;b<=255;b+=15){
    lcd.fillScreen(TFT_BLACK);
    lcd.setTextColor(lcd.color565(b,b,b));
    lcd.setCursor(55,100);
    lcd.print("HONDA");
    delay(50);
  }
  for (int b=255;b>=0;b-=15){
    lcd.fillScreen(TFT_BLACK);
    lcd.setTextColor(lcd.color565(b,b,b));
    lcd.setCursor(55,100);
    lcd.print("HONDA");
    delay(50);
  }
  lcd.fillScreen(TFT_BLACK);
}

// ====== OBD READ ======
bool OBDGetPID(byte pid, float& outVal) {
  if (!SerialBT.connected()) return false;

  SerialBT.printf("01 %02X\r", pid);

  unsigned long t0 = millis();
  String resp="";
  while (millis()-t0<200) {
    if (SerialBT.available()) {
      resp+=(char)SerialBT.read();
      if (resp.indexOf(">")!=-1) break;
    }
  }

  resp.replace(" ","");
  resp.replace("\r","");
  resp.replace("\n","");

  int idx=resp.indexOf("410");
  if(idx==-1)return false;

  int A=strtol(resp.substring(idx+3,idx+5).c_str(),NULL,16);
  int B=strtol(resp.substring(idx+5,idx+7).c_str(),NULL,16);

  switch(pid){
    case 0x0D: outVal=A; return true;
    case 0x0C: outVal=((A*256)+B)/4.0f; return true;
    case 0x05: outVal=A-40; return true;
    case 0x42: outVal=((A*256)+B)/1000.0f; return true;
  }
  return false;
}

// ====== DRAW GAUGES ======
void drawGauges(float spd, float rpm, float ect, float batt) {

  eraseArc(lastSpeed,spd,0,MAX_SPEED_KMH,SPEED_R,SPEED_W);
  eraseArc(lastRPM,rpm,0,MAX_RPM,RPM_R,RPM_W);

  drawArc(ANGLE_START,mapAngle(spd,0,MAX_SPEED_KMH),SPEED_R,SPEED_W,COL_SPEED);
  drawArc(ANGLE_START,mapAngle(rpm,0,MAX_RPM),RPM_R,RPM_W,COL_RPM);

  if(rpm>REDLINE_RPM)
    drawArc(mapAngle(REDLINE_RPM,0,MAX_RPM),mapAngle(rpm,0,MAX_RPM),RPM_R,RPM_W,COL_HOT);

  lastSpeed=spd;
  lastRPM=rpm;

  // SPEED
  lcd.fillRect(CX-45,CY-20,90,40,TFT_BLACK);
  lcd.setTextColor(COL_SPEED);
  lcd.setTextSize(SPEED_TEXT_SIZE);
  lcd.setCursor(CX-35,CY-10);
  lcd.printf("%d",(int)spd);

  lcd.setTextSize(2);
  lcd.setCursor(CX-25,CY+20);
  lcd.print("km/h");

  // RPM
  lcd.fillRect(CX-35,CY-55,70,30,TFT_BLACK);
  lcd.setTextColor(COL_RPM);
  lcd.setTextSize(RPM_TEXT_SIZE);
  lcd.setCursor(CX-28,CY-50);
  lcd.printf("%d",(int)rpm);

  // COOLANT BAR
  uint16_t ectColor=(ect>=105?COL_WARN:COL_COOL);
  lcd.fillRect(20,200,200,10,TFT_BLACK);
  lcd.fillRect(20,200,map(ect,0,MAX_COOLANT,0,200),10,ectColor);

  lcd.fillRect(80,210,80,20,TFT_BLACK);
  lcd.setCursor(90,212);
  lcd.setTextColor(ectColor);
  lcd.printf("%d C",(int)ect);

  // BATTERY
  lcd.fillRect(20,175,200,10,TFT_BLACK);
  uint16_t vbcol=(batt<11.8?COL_WARN:COL_WHITE);
  lcd.fillRect(20,175,map(batt*10,100,150,0,200),10,vbcol);

  lcd.fillRect(80,155,80,20,TFT_BLACK);
  lcd.setCursor(90,155);
  lcd.setTextColor(COL_WHITE);
  lcd.printf("%.1fV",batt);

  // VTEC
  if(rpm>VTEC_RPM) lcd.fillCircle(CX,CY-70,15,COL_VTEC);
  else             lcd.fillCircle(CX,CY-70,15,TFT_BLACK);
}

// ====== SETUP ======
void setup() {

  pinMode(2,OUTPUT);
  digitalWrite(2,HIGH);

  Button_Init(BUTTON_PIN);

  lcd.init();
  lcd.setBrightness(255);

  drawHondaLogo();

  SerialBT.begin("KNOMI");
  SerialBT.connect(OBD_NAME);

  unsigned long start=millis();
  while(!SerialBT.connected() && millis()-start<5000) delay(50);

  if(!SerialBT.connected()) demoMode=true;
}

// ====== LOOP ======
void loop() {

  // BUTTON HANDLING
  v_btn_t btn = Button_GetAction(BUTTON_PIN);
  if (btn == BTN_CLICK) {
    brightnessIndex++;
    if(brightnessIndex>4)brightnessIndex=0;
    lcd.setBrightness(brightnessSteps[brightnessIndex]);
  }

  // DATA
  if(!demoMode && SerialBT.connected()) {
    float v;
    if(OBDGetPID(0x0D,v)) rawSpeed=v;
    if(OBDGetPID(0x0C,v)) rawRPM=v;
    if(OBDGetPID(0x05,v)) rawECT=v;
    if(OBDGetPID(0x42,v)) rawVolt=v;
  }
  else {
    float t=millis();
    rawSpeed=(sin(t*0.0015f)+1)*0.5f*MAX_SPEED_KMH;
    rawRPM  =(sin(t*0.0018f)+1)*0.5f*MAX_RPM;
    rawECT  =(sin(t*0.0009f)+1)*0.5f*MAX_COOLANT;
    rawVolt =12.5+0.9f*sin(t*0.0007f);
  }

  dspeed=smooth(dspeed,rawSpeed);
  drpm  =smooth(drpm,rawRPM);
  dtemp =smooth(dtemp,rawECT);
  dvolt =smooth(dvolt,rawVolt,0.08);

  drawGauges(dspeed,drpm,dtemp,dvolt);

  delay(20);
}
