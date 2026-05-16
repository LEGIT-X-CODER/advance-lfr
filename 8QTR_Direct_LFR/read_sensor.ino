// ─── Sensor Reading — Direct Analog (No MUX) ───
// Uses global 'out' pointer for output (USB or Bluetooth)

void read_black_line() {
  sumOnSensor = 0;
  sensorWight = 0;
  bitSensor = 0;

  for (int i = 0; i < sensorNumber; i++) {
    sensorADC[i] = analogRead(sensorPins[i]);  // Direct read from A0-A7

    if (sensorADC[i] > Reference_ADC[i]) {
      if (inverseON == 0) {
        sensorDigital[i] = 1;
      } else {
        sensorDigital[i] = 0;
      }
    } else {
      if (inverseON == 0) {
        sensorDigital[i] = 0;
      } else {
        sensorDigital[i] = 1;
      }
    }

    sumOnSensor += sensorDigital[i];
    sensorWight += sensorDigital[i] * WeightValue[i];
    bitSensor += sensorDigital[i] * bitWeight[(sensorNumber - 1) - i];
  }
}

// Print raw analog values
void print_analog_values() {
  out->print(F("A: "));
  for (int i = 0; i < sensorNumber; i++) {
    sensorADC[i] = analogRead(sensorPins[i]);
    out->print(sensorADC[i]);
    out->print(F("\t"));
  }
  out->println();
}

// Print digital values
void print_digital_values() {
  read_black_line();
  out->print(F("D: "));
  for (int i = 0; i < sensorNumber; i++) {
    out->print(sensorDigital[i]);
    out->print(F(" "));
  }
  out->print(F("| Bit:"));
  out->print(bitSensor);
  out->print(F(" Inv:"));
  out->println(inverseON ? "ON" : "OFF");
}
