/*
  14CH MUX LFR — OLED + Bluetooth + USB Serial
  14 Sensors via CD74HC4067 MUX (ch 0-13)
  MUX: S0=A0, S1=A1, S2=A2, S3=D4, SIG=A3
  OLED: I2C on A4(SDA), A5(SCL)
  Motors: PWM on pins 5, 6, 9, 10
  Bluetooth: SoftwareSerial 2(RX), 3(TX)
  Button 7 = ENTER | Button 8 = DOWN
*/

#include "U8glib.h"
U8GLIB_SSD1306_128X64 u8g(U8G_I2C_OPT_DEV_0 | U8G_I2C_OPT_NO_ACK | U8G_I2C_OPT_FAST);

#include <EEPROM.h>
#include <SoftwareSerial.h>

// ─── Bluetooth ───
#define BT_RX 2
#define BT_TX 3
SoftwareSerial bt(BT_RX, BT_TX);
Stream* out = &Serial;

// ─── MUX Pins ───
#define S0 A0
#define S1 A1
#define S2 A2
#define S3 4
#define SIG_PIN A3

// ─── Sensor Config ───
#define sensorNumber 14

// ─── Motor Pins ───
#define right_motor_forward   6
#define right_motor_backward  5
#define left_motor_forward    9
#define left_motor_backward   10

// ─── Buttons ───
#define BUTTON_ENTER  7
#define BUTTON_DOWN   8

// ─── LED ───
#define led 13

// ─── Sensor Variables ───
int sensorADC[sensorNumber];
int sensorDigital[sensorNumber];
int bitWeight[sensorNumber]   = {1,2,4,8,16,32,64,128,256,512,1024,2048,4096,8192};
int WeightValue[sensorNumber] = {10,20,30,40,50,60,70,80,90,100,110,120,130,140};
int theshold = 500;
int sumOnSensor;
int sensorWight;
int bitSensor;
int Max_ADC[sensorNumber];
int Min_ADC[sensorNumber];
int Reference_ADC[sensorNumber];

// ─── PID ───
float line_position;
float error;
float center_position = 75;
float derivative, previous_error;
int base_speed = 220;
int kp = 5;
int kd = 800;

// ─── Turns ───
String direction = "straight";
int delay_before_turn = 75;
int turnSpeed = 240;
#define stop_time 100
bool inverseON = 0;
uint16_t test_time = 500;
int measured_distance = 30;

// ─── Front page sensor arc positions ───
const uint8_t sPosX[14] = {4,13,22,31,40,49,58,67,76,85,94,103,112,121};
const uint8_t sPosY[14] = {62,52,44,38,33,30,28,28,30,33,38,44,52,62};

// ─── Menu ───
const int NUM_ITEMS = 6;
const int MAX_ITEM_LENGTH = 16;
char menu_items[NUM_ITEMS][MAX_ITEM_LENGTH] = {
  {"Line Follow"},
  {"Calibrate"},
  {"Analog View"},
  {"Digital View"},
  {"Motor Test"},
  {"Back"}
};
int button_enter_clicked = 0;
int button_down_clicked = 0;
int item_selected = 0;
int item_sel_previous;
int item_sel_next;

// ─── Helpers ───
bool anyInput() { return Serial.available() || bt.available(); }

void flushInput() {
  while (Serial.available()) Serial.read();
  while (bt.available()) bt.read();
}

String readLine(Stream* s) {
  String line = "";
  unsigned long start = millis();
  while (millis() - start < 100) {
    if (s->available()) {
      char c = s->read();
      if (c == '\n' || c == '\r') { if (line.length() > 0) break; continue; }
      line += c;
      start = millis();
    }
  }
  line.trim();
  return line;
}

// ─── SETUP ───
void setup() {
  Serial.begin(9600);
  bt.begin(9600);
  u8g.setColorIndex(1);

  pinMode(S0, OUTPUT); pinMode(S1, OUTPUT);
  pinMode(S2, OUTPUT); pinMode(S3, OUTPUT);
  pinMode(BUTTON_ENTER, INPUT_PULLUP);
  pinMode(BUTTON_DOWN, INPUT_PULLUP);
  pinMode(led, OUTPUT);
  pinMode(left_motor_forward, OUTPUT);
  pinMode(left_motor_backward, OUTPUT);
  pinMode(right_motor_forward, OUTPUT);
  pinMode(right_motor_backward, OUTPUT);
  digitalWrite(left_motor_forward, LOW);
  digitalWrite(left_motor_backward, LOW);
  digitalWrite(right_motor_forward, LOW);
  digitalWrite(right_motor_backward, LOW);

  LoadCalibration();
  out = &Serial; printHelp();
  out = &bt;     printHelp();
  out = &Serial;
}

// ─── LOOP ───
void loop() {
  if (Serial.available()) { out = &Serial; String cmd = readLine(&Serial); if (cmd.length() > 0) processCommand(cmd); }
  if (bt.available())     { out = &bt;     String cmd = readLine(&bt);     if (cmd.length() > 0) processCommand(cmd); }

  // Front page
  read_black_line();
  u8g.firstPage();
  do {
    u8g.setFont(u8g_font_7x14B);
    u8g.drawStr(15, 12, "14CH MUX LFR");
    u8g.setFont(u8g_font_profont12);
    for (int i = 0; i < sensorNumber; i++) {
      u8g.setPrintPos(sPosX[i], sPosY[i]);
      u8g.print(sensorDigital[i]);
    }
  } while (u8g.nextPage());

  if (button(BUTTON_DOWN) == 1) menu();
}

// ─── COMMANDS ───
void processCommand(String cmd) {
  if (cmd.length() == 1) {
    char c = cmd.charAt(0);
    switch (c) {
      case 'H': case 'h': printHelp(); break;
      case 'A': case 'a':
        out->println(F(">>ANALOG"));  flushInput();
        while (!anyInput()) { print_analog_values(); delay(200); }
        flushInput(); out->println(F(">>STOP")); break;
      case 'D': case 'd':
        out->println(F(">>DIGITAL")); flushInput();
        while (!anyInput()) { print_digital_values(); delay(200); }
        flushInput(); out->println(F(">>STOP")); break;
      case 'B': case 'b':
        out->println(F(">>BIT")); flushInput();
        while (!anyInput()) {
          read_black_line();
          out->print(F("B:")); out->print(bitSensor);
          out->print(F(" S:")); out->print(sumOnSensor);
          out->print(F(" P:"));
          if (sumOnSensor > 0) out->print(sensorWight / sumOnSensor);
          else out->print(F("-"));
          out->println(); delay(200);
        }
        flushInput(); out->println(F(">>STOP")); break;
      case 'V': case 'v':
        read_black_line();
        out->print(F("D:"));
        for (int i = 0; i < sensorNumber; i++) out->print(sensorDigital[i]);
        out->print(F(" B:")); out->print(bitSensor);
        out->print(F(" P:"));
        if (sumOnSensor > 0) out->println(sensorWight / sumOnSensor);
        else out->println(F("-")); break;
      case 'C': case 'c': calibrateSensor(); break;
      case 'L': case 'l': show_calibration(); break;
      case 'T': case 't': motor_test(); break;
      case 'R': case 'r': out->println(F(">>RUN")); delay(1000); PID_Controller(base_speed,kp,kd); break;
      case 'I': case 'i': inverseON=!inverseON; digitalWrite(led,inverseON);
        out->print(F("Inv:")); out->println(inverseON?"ON":"OFF"); break;
      case '?': printCurrentParams(); break;
      default: out->print(F("?:")); out->println(c); break;
    }
  } else {
    char p = cmd.charAt(0); int v = cmd.substring(1).toInt();
    switch (p) {
      case 'P': case 'p': kp=v; out->print(F("Kp=")); out->println(kp); break;
      case 'K': case 'k': kd=v; out->print(F("Kd=")); out->println(kd); break;
      case 'S': case 's': base_speed=constrain(v,0,255); out->print(F("Spd=")); out->println(base_speed); break;
      case 'E': case 'e': delay_before_turn=v; out->print(F("Dly=")); out->println(delay_before_turn); break;
      case 'U': case 'u': turnSpeed=constrain(v,0,255); out->print(F("TSpd=")); out->println(turnSpeed); break;
      default: out->print(F("?:")); out->println(cmd); break;
    }
  }
}

void printCurrentParams() {
  out->print(F("Kp=")); out->print(kp);
  out->print(F(" Kd=")); out->print(kd);
  out->print(F(" Spd=")); out->print(base_speed);
  out->print(F(" Dly=")); out->print(delay_before_turn);
  out->print(F(" TSpd=")); out->print(turnSpeed);
  out->print(F(" Inv=")); out->println(inverseON?"ON":"OFF");
}

void printHelp() {
  out->println(F("=14CH MUX LFR="));
  out->println(F("H A D B V C L T R I ?"));
  out->println(F("P<v> K<v> S<v> E<v> U<v>"));
}
