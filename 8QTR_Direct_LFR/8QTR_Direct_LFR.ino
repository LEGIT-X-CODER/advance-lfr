/*
  8QTR Direct LFR — Bluetooth + USB Serial Command Interface
  8 Sensors: A0-A7 (direct analog read)
  Motors: PWM on pins 5, 6, 9, 10
  Bluetooth: SoftwareSerial on pins 2(RX), 3(TX)
  Button 7 = Calibration | Button 8 = LFR Run

  Serial Commands (works on USB & Bluetooth, 9600 baud):
  ── ACTION COMMANDS (single letter) ──
    H = Help (show commands)
    A = Analog values (continuous, send any key to stop)
    D = Digital values (continuous)
    B = Bit sensor view (continuous)
    V = Snapshot (all values once)
    C = Calibrate sensors
    L = Load/show calibration data
    T = Motor test
    R = Run LFR (PID)
    I = Toggle inverse mode

  ── PARAMETER COMMANDS (letter + number) ──
    P<val>  = Set Kp          (e.g. P10)
    K<val>  = Set Kd          (e.g. K800)
    S<val>  = Set base Speed  (e.g. S200)
    E<val>  = Set delay before turn (e.g. E75)
    U<val>  = Set turn Speed  (e.g. U200)
*/

#include <EEPROM.h>
#include <SoftwareSerial.h>

// ─── Bluetooth (HC-05/HC-06) ───
#define BT_RX 2  // Arduino RX ← BT TX
#define BT_TX 3  // Arduino TX → BT RX
SoftwareSerial bt(BT_RX, BT_TX);

// ─── Output Stream (points to whoever sent the command) ───
Stream* out = &Serial;

// ─── Sensor Pins (Direct Analog — No MUX) ───
#define sensorNumber 8
const uint8_t sensorPins[sensorNumber] = { A7, A6, A5, A4, A3, A2, A1, A0 };

// ─── Motor Pins (PWM on all direction pins) ───
#define right_motor_forward   6   // PWM — Right Forward
#define right_motor_backward  5   // PWM — Right Backward
#define left_motor_forward    9   // PWM — Left Forward
#define left_motor_backward   10  // PWM — Left Backward

// ─── Button Pins ───
#define BUTTON_CALIBRATE  7   // Calibration button
#define BUTTON_RUN        8   // LFR Run button

// ─── LED ───
#define led 13  // Built-in LED

// ─── Sensor Variables ───
int sensorADC[sensorNumber];
int sensorDigital[sensorNumber];
int bitWeight[sensorNumber] = { 1, 2, 4, 8, 16, 32, 64, 128 };
int WeightValue[sensorNumber] = { 10, 20, 30, 40, 50, 60, 70, 80 };
int theshold = 500;
int sumOnSensor;
int sensorWight;
int bitSensor;
int Max_ADC[sensorNumber];
int Min_ADC[sensorNumber];
int Reference_ADC[sensorNumber];

// ─── PID Variables ───
float line_position;
float error;
float center_position = 45;
float derivative, previous_error;
int base_speed = 220;
int kp = 5;
int kd = 800;

// ─── Turns Variable (now variables, not #define — tunable at runtime) ───
String direction = "straight";
int delay_before_turn = 75;
int turnSpeed = 240;

// ─── Timers ───
#define stop_time 100

// ─── Inverse Parameter ───
bool inverseON = 0;

// ─── Distance Calibration Parameters ───
uint16_t test_time = 500;
int measured_distance = 30;


// ─── Helper: check if any serial has data ───
bool anyInput() {
  return Serial.available() || bt.available();
}

// ─── Helper: flush all serial input ───
void flushInput() {
  while (Serial.available()) Serial.read();
  while (bt.available()) bt.read();
}

// ─── Helper: read full command line from a stream (with timeout) ───
String readLine(Stream* s) {
  String line = "";
  unsigned long start = millis();
  while (millis() - start < 100) {  // 100ms timeout
    if (s->available()) {
      char c = s->read();
      if (c == '\n' || c == '\r') {
        if (line.length() > 0) break;  // ignore leading newlines
        continue;
      }
      line += c;
      start = millis();  // reset timeout on each char
    }
  }
  line.trim();
  return line;
}


//************************************SETUP***************************************
void setup() {
  Serial.begin(9600);
  bt.begin(9600);

  // Sensor pins as INPUT
  for (int i = 0; i < sensorNumber; i++) {
    pinMode(sensorPins[i], INPUT);
  }

  // Button pins
  pinMode(BUTTON_CALIBRATE, INPUT_PULLUP);
  pinMode(BUTTON_RUN, INPUT_PULLUP);

  // LED
  pinMode(led, OUTPUT);

  // Motor pins (all PWM)
  pinMode(left_motor_forward, OUTPUT);
  pinMode(left_motor_backward, OUTPUT);
  pinMode(right_motor_forward, OUTPUT);
  pinMode(right_motor_backward, OUTPUT);
  digitalWrite(left_motor_forward, LOW);
  digitalWrite(left_motor_backward, LOW);
  digitalWrite(right_motor_forward, LOW);
  digitalWrite(right_motor_backward, LOW);

  LoadCalibration();  // load calibration from EEPROM

  // Send help to both
  out = &Serial;
  printHelp();
  out = &bt;
  printHelp();
  out = &Serial;  // default back to USB
}


//************************************LOOP***************************************
void loop() {
  // ─── Check USB Serial Commands ───
  if (Serial.available()) {
    out = &Serial;
    String cmd = readLine(&Serial);
    if (cmd.length() > 0) processCommand(cmd);
  }

  // ─── Check Bluetooth Commands ───
  if (bt.available()) {
    out = &bt;
    String cmd = readLine(&bt);
    if (cmd.length() > 0) processCommand(cmd);
  }

  // ─── Check Physical Buttons ───
  if (button(BUTTON_CALIBRATE) == 1) {
    out = &Serial;  // button output goes to USB
    calibrateSensor();
  }
  if (button(BUTTON_RUN) == 1) {
    out = &Serial;
    out->println(F(">>> LFR RUNNING! (Button) <<<"));
    delay(500);
    PID_Controller(base_speed, kp, kd);
  }
}


//************************************COMMAND PROCESSING***************************************
void processCommand(String cmd) {

  // ─── Single character = ACTION command ───
  if (cmd.length() == 1) {
    char c = cmd.charAt(0);
    switch (c) {
      case 'H': case 'h':
        printHelp();
        break;

      case 'A': case 'a':
        out->println(F(">>> ANALOG (any key to stop) <<<"));
        flushInput();
        while (!anyInput()) {
          print_analog_values();
          delay(200);
        }
        flushInput();
        out->println(F(">>> STOPPED <<<"));
        break;

      case 'D': case 'd':
        out->println(F(">>> DIGITAL (any key to stop) <<<"));
        flushInput();
        while (!anyInput()) {
          print_digital_values();
          delay(200);
        }
        flushInput();
        out->println(F(">>> STOPPED <<<"));
        break;

      case 'B': case 'b':
        out->println(F(">>> BIT SENSOR (any key to stop) <<<"));
        flushInput();
        while (!anyInput()) {
          read_black_line();
          out->print(F("Bit:"));
          out->print(bitSensor);
          out->print(F(" Bin:"));
          for (int i = (sensorNumber - 1); i >= 0; i--) {
            out->print(bitRead(bitSensor, i));
          }
          out->print(F(" Sum:"));
          out->print(sumOnSensor);
          out->print(F(" Pos:"));
          if (sumOnSensor > 0) out->print(sensorWight / sumOnSensor);
          else out->print(F("---"));
          out->println();
          delay(200);
        }
        flushInput();
        out->println(F(">>> STOPPED <<<"));
        break;

      case 'V': case 'v':
        read_black_line();
        out->println(F("--- Sensor Snapshot ---"));
        out->print(F("ADC: "));
        for (int i = 0; i < sensorNumber; i++) {
          out->print(sensorADC[i]); out->print(F("\t"));
        }
        out->println();
        out->print(F("DIG: "));
        for (int i = 0; i < sensorNumber; i++) {
          out->print(sensorDigital[i]); out->print(F("\t"));
        }
        out->println();
        out->print(F("Bit:")); out->print(bitSensor);
        out->print(F(" Pos:"));
        if (sumOnSensor > 0) out->println(sensorWight / sumOnSensor);
        else out->println(F("---"));
        break;

      case 'C': case 'c':
        calibrateSensor();
        break;

      case 'L': case 'l':
        show_calibration();
        break;

      case 'T': case 't':
        motor_test();
        break;

      case 'R': case 'r':
        out->println(F(">>> LFR RUNNING! <<<"));
        delay(1000);
        PID_Controller(base_speed, kp, kd);
        break;

      case 'I': case 'i':
        inverseON = !inverseON;
        digitalWrite(led, inverseON);
        out->print(F("Inverse: "));
        out->println(inverseON ? "ON" : "OFF");
        break;

      case '?':
        printCurrentParams();
        break;

      default:
        out->print(F("Unknown: "));
        out->println(c);
        printHelp();
        break;
    }
  }
  // ─── Multi-character = PARAMETER command (letter + number) ───
  else {
    char prefix = cmd.charAt(0);
    int value = cmd.substring(1).toInt();

    switch (prefix) {
      case 'P': case 'p':
        kp = value;
        out->print(F("Kp = "));
        out->println(kp);
        break;

      case 'K': case 'k':
        kd = value;
        out->print(F("Kd = "));
        out->println(kd);
        break;

      case 'S': case 's':
        base_speed = constrain(value, 0, 255);
        out->print(F("Speed = "));
        out->println(base_speed);
        break;

      case 'E': case 'e':
        delay_before_turn = value;
        out->print(F("Delay before turn = "));
        out->println(delay_before_turn);
        break;

      case 'U': case 'u':
        turnSpeed = constrain(value, 0, 255);
        out->print(F("Turn speed = "));
        out->println(turnSpeed);
        break;

      default:
        out->print(F("Unknown param: "));
        out->println(cmd);
        printHelp();
        break;
    }
  }
}


//************************************DISPLAY FUNCTIONS***************************************
void printCurrentParams() {
  out->println(F("--- Current Parameters ---"));
  out->print(F("Kp = ")); out->println(kp);
  out->print(F("Kd = ")); out->println(kd);
  out->print(F("Speed = ")); out->println(base_speed);
  out->print(F("Delay before turn = ")); out->println(delay_before_turn);
  out->print(F("Turn speed = ")); out->println(turnSpeed);
  out->print(F("Inverse = ")); out->println(inverseON ? "ON" : "OFF");
  out->println(F("--------------------------"));
}

void printHelp() {
  out->println(F(""));
  out->println(F("==== 8QTR Direct LFR ===="));
  out->println(F("-- Actions (single key) --"));
  out->println(F(" H = Help"));
  out->println(F(" A = Analog (continuous)"));
  out->println(F(" D = Digital (continuous)"));
  out->println(F(" B = BitSensor (continuous)"));
  out->println(F(" V = Snapshot (once)"));
  out->println(F(" C = Calibrate sensors"));
  out->println(F(" L = Show calibration"));
  out->println(F(" T = Motor test"));
  out->println(F(" R = Run LFR"));
  out->println(F(" I = Toggle inverse"));
  out->println(F(" ? = Show parameters"));
  out->println(F("-- Tuning (letter+val) --"));
  out->println(F(" P<v> = Kp     (e.g. P10)"));
  out->println(F(" K<v> = Kd     (e.g. K800)"));
  out->println(F(" S<v> = Speed  (e.g. S200)"));
  out->println(F(" E<v> = Delay  (e.g. E75)"));
  out->println(F(" U<v> = TurnSpd(e.g. U200)"));
  out->println(F("========================="));
  out->println(F(""));
}
