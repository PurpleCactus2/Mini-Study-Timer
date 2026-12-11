#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Fonts/Org_01.h>
#include <SimpleEncoder.h>
#include <Timer.h>

//OLED setup
const int ScreenWidth = 128;
const int ScreenHeight = 32;
Adafruit_SSD1306 display(ScreenWidth, ScreenHeight, &Wire, -1);
static const unsigned char PROGMEM image_music_pause_bits[] = {0xf9,0xf0,0x89,0x10,0x89,0x10,0x89,0x10,0x89,0x10,0x89,0x10,0x89,0x10,0x89,0x10,0x89,0x10,0x89,0x10,0x89,0x10,0x89,0x10,0x89,0x10,0x89,0x10,0xf9,0xf0,0x00,0x00};

//Button setup
const int SW1 = 3;
const int SW2 = 4;

//Rotary encoder setup
const int ENC_A = 20;
const int ENC_B = 10;
const int ButtonPin = 8;
long DialValue;
long MinDial = 0;
long MaxDial = 99;
SimpleEncoder encoder(ButtonPin, ENC_A, ENC_B, DialValue, MinDial, MaxDial, 0.5);

//LED setup
const int LEDR = 5;
const int LEDG = 21;

//Logic Setup
bool TimerActive = false;
bool TimerPaused = false;
bool TimerSet = false;
bool TimerReady = false;
bool SetTimerActive = false;
bool SetTimerPaused = false;
bool HourState = false;
bool MinuteState = false;
bool SW1State = false;
bool SW2State = false;
bool SW1PrevState = true;
bool SW2PrevState = true;
unsigned long SW1LastDebounceTime = 0;
unsigned long SW1DebounceDelay = 200;
unsigned long SW2LastDebounceTime = 0;
unsigned long SW2DebounceDelay = 200;
unsigned long TimerMinutes = 0;
unsigned long TimerHours = 0;
unsigned long TimerSeconds = 0;
unsigned long PrevSeconds = 0;
unsigned long PrevSetSeconds = 0;
unsigned long SetMinutes = 0;
unsigned long SetHours = 0;
unsigned long SetSeconds = 0;
unsigned long TargetMs = 0;

Timer Timer;

//Config
bool DoTitle = true;
bool ShowSeconds = true;

void setup() {
  Serial.begin(9600);

  pinMode(SW1, INPUT_PULLUP);
  pinMode(SW2, INPUT_PULLUP);

  pinMode(LEDR, OUTPUT);
  pinMode(LEDG, OUTPUT);

  pinMode(ENC_A, INPUT_PULLUP);
  pinMode(ENC_B, INPUT_PULLUP);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("Screen not found");
    while (true) {
    }
  }

  Serial.println("Screen started succesfully");

  if (DoTitle) {
    display.clearDisplay();
    //Title
    display.setTextColor(1);
    display.setTextWrap(false);
    display.setCursor(2, 2);
    display.print("Mini Study Timer");
    //Name
    display.setFont(&Org_01);
    display.setCursor(2, 29);
    display.print("Balint Koch");
    display.display();
    delay(1000);
  }
  
  DrawTimer(0, 0, 0);
  digitalWrite(LEDR, HIGH);
}

void loop() {

  SW1State = digitalRead(SW1);
  SW2State = digitalRead(SW2);

  //SW1 Logic
  if (SW1State == LOW && SW1PrevState == HIGH) {
    if ((millis() - SW1LastDebounceTime) > SW1DebounceDelay) {

      if (!TimerActive && !TimerPaused && !TimerSet && !SetTimerActive && !TimerReady && !SetTimerPaused) { //Timer Start
      
      Timer.start();
      TimerActive = true;
      digitalWrite(LEDR, LOW);
      digitalWrite(LEDG, HIGH);
      Serial.println("Timer started");

    } else if (TimerActive) { //Timer Pause

      Timer.pause();
      TimerActive = false;
      TimerPaused = true;
      digitalWrite(LEDR, HIGH);
      digitalWrite(LEDG, LOW);
      Serial.println("Timer paused");
      DrawTimer(TimerHours, TimerMinutes, TimerSeconds);

    } else if (TimerPaused) { //Timer Resume

      Timer.resume();
      TimerPaused = false;
      TimerActive = true;
      digitalWrite(LEDR, LOW);
      digitalWrite(LEDG, HIGH);
      Serial.println("Timer resumed");
      DrawTimer(TimerHours, TimerMinutes, TimerSeconds);

    } else if (TimerSet && HourState) { //Set Minutes

      HourState = false;
      MinuteState = true;
      encoder.setValue(SetMinutes);
      Serial.println("Setting: Minutes");
      DrawTimer(SetHours, SetMinutes, SetSeconds);

    } else if (TimerSet && MinuteState) { //Set Hours

      HourState = true;
      MinuteState = false;
      encoder.setValue(SetHours);
      Serial.println("Setting: Hours");
      DrawTimer(SetHours, SetMinutes, SetSeconds);

    } else if (TimerReady) { //Start Set Timer

      TargetMs = (SetHours * 3600 + SetMinutes * 60) * 1000;

      if (TargetMs != 0) {

      Timer.start();
      TimerActive = false;
      TimerPaused = false;
      TimerSet = false;
      TimerReady = false;
      HourState = false;
      MinuteState = false;
      SetTimerActive = true;
      digitalWrite(LEDR, LOW);
      digitalWrite(LEDG, HIGH);
      Serial.println("Set timer started");

      } else {
      
      TimerReady = false;
      SetHours = 0;
      SetMinutes = 0;
      SetSeconds = 0;
      Serial.println("Timer reset");
      DrawTimer(0, 0, 0);
      }

    } else if (SetTimerActive) { //Pause Set Timer

      Timer.pause();
      SetTimerActive = false;
      SetTimerPaused = true;
      digitalWrite(LEDR, HIGH);
      digitalWrite(LEDG, LOW);
      DrawTimer(SetHours, SetMinutes, SetSeconds);

    } else if (SetTimerPaused) { //Resume Set Timer

      Timer.resume();
      SetTimerPaused = false;
      SetTimerActive = true;
      digitalWrite(LEDR, LOW);
      digitalWrite(LEDG, HIGH);
      Serial.println("Set timer resumed");
      DrawTimer(SetHours, SetMinutes, SetSeconds);

    }
    SW1LastDebounceTime = millis();
    }
  }
  SW1PrevState = SW1State;
  //------------------------------------------------------------------------
  
  //SW2 Logic
  if (SW2State == LOW && SW2PrevState == HIGH) {
    if ((millis() - SW2LastDebounceTime) > SW2DebounceDelay) {

      if (TimerActive || TimerPaused) {

        Timer.stop();
        TimerPaused = false;
        TimerActive = false;
        digitalWrite(LEDR, HIGH);
        digitalWrite(LEDG, LOW);
        Serial.println("Timer reset");
        DrawTimer(0, 0, 0);

      } else if (!TimerActive && !TimerPaused && !TimerSet && !TimerReady && !SetTimerActive && !SetTimerPaused) {

        TimerSet = true;
        TimerReady = false;
        HourState = true;
        MinuteState = false;
        encoder.setValue(0);
        Serial.println("Setting timer");
        Serial.println("Setting: Hours");
        DrawTimer(0, 0, 0);

      } else if (TimerSet) {

        TimerSet = false;
        TimerReady = true;
        HourState = false;
        MinuteState = false;
        Serial.println("Stopped setting timer");
        DrawTimer(SetHours, SetMinutes, 0);

      } else if (TimerReady) {

        TimerSet = false;
        TimerReady = false;
        HourState = false;
        MinuteState = false;
        SetHours = 0;
        SetMinutes = 0;
        SetSeconds = 0;
        Serial.println("Timer Reset");
        DrawTimer(0, 0, 0);

      } else if (SetTimerActive || SetTimerPaused) {

        Timer.stop();
        SetTimerActive = false;
        SetTimerPaused = false;
        SetHours = 0;
        SetMinutes = 0;
        SetSeconds = 0;
        digitalWrite(LEDR, HIGH);
        digitalWrite(LEDG, LOW);
        Serial.println("Set timer reset");
        DrawTimer(0, 0, 0);
      }
      SW2LastDebounceTime = millis();
    }
  }
  SW2PrevState = SW2State;
  //------------------------------------------------------------------------

  if (TimerSet && encoder.changing()) {
    if (HourState) {

      SetHours = encoder.getValue();
      DrawTimer(SetHours, SetMinutes, 0);

    } else if (MinuteState) {

      SetMinutes = encoder.getValue();
      DrawTimer(SetHours, SetMinutes, 0);
    }
  }

  unsigned long Elapsed = Timer.read();

  //Timer Logic
  if (TimerActive) { 

    TimerSeconds = (Elapsed / 1000) % 60;
    TimerMinutes = (Elapsed / 60000) % 60;
    TimerHours = Elapsed / 3600000;

  } else if (SetTimerActive) {

    unsigned long Remaining;

    if (Elapsed >= TargetMs) {

      SetTimerActive = false;
      Remaining = 0;
      SetHours = 0;
      SetMinutes = 0;
      SetSeconds = 0;
      digitalWrite(LEDR, HIGH);
      digitalWrite(LEDG, LOW);
      Serial.println("Timer stopped");
      DrawTimer(0, 0, 0);

    } else {

      Remaining = TargetMs - Elapsed;
      unsigned long RemSeconds = (Remaining + 999) / 1000;

      SetHours = RemSeconds / 3600;
      SetMinutes = (RemSeconds / 60) % 60;
      SetSeconds = RemSeconds % 60;
    }
    
  }
  //------------------------------------------------------------------------

  //Display Logic
  if (TimerSeconds != PrevSeconds) {

    PrevSeconds = TimerSeconds;
    DrawTimer(TimerHours, TimerMinutes, TimerSeconds);
    Serial.print("Current seconds: ");
    Serial.println(TimerSeconds);

  } else if (SetSeconds != PrevSetSeconds) {

    PrevSetSeconds = SetSeconds;
    DrawTimer(SetHours, SetMinutes, SetSeconds);
    Serial.print("Current seconds: ");
    Serial.println(SetSeconds);
  }
  //------------------------------------------------------------------------
}
  

void DrawTimer(unsigned long Hours, unsigned long Minutes, unsigned long Seconds) {
  display.clearDisplay();
  // Hours
  display.setTextColor(1);
  display.setTextSize(2);
  display.setTextWrap(false);
  display.setCursor(37, 9);
  display.print(Hours);
  // Minutes
  display.setCursor(69, 9);
  display.print(Minutes);
  // ":"
  display.setCursor(59, 9);
  display.print(":");
   // Seconds
  if (ShowSeconds) {
   display.setTextSize(1);
   display.setCursor(93, 16);
   display.print(Seconds);
  }
  //Record
  if (TimerSet) {
    display.fillRect(119, 2, 7, 7, 1);
  }
  //Hours Set
  if (HourState) {
    display.setTextSize(2);
    display.setCursor(14, 1);
    display.print("H");
  }
  //Minutes Set
  if (MinuteState) {
    display.setCursor(14, 17);
    display.print("M");
  }
  //Paused
  if (TimerPaused || SetTimerPaused) {
    display.drawBitmap(13, 8, image_music_pause_bits, 12, 16, 1);
  }
  display.display();
}
