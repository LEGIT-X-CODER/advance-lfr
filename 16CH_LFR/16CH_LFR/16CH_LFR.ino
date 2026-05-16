/*
  16CH MUX LFR — OLED + Bluetooth + USB Serial
  16 Sensors via CD74HC4067 MUX (ch 0-15)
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
    u8g.drawStr(15, 12, "16CH MUX LFR");
    u8g.setFont(u8g_font_profont10);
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
  out->println(F("=16CH MUX LFR="));
  out->println(F("H A D B V C L T R I ?"));
  out->println(F("P<v> K<v> S<v> E<v> U<v>"));
}
