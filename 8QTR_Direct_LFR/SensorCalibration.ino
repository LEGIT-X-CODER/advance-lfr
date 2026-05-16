// ─── Sensor Calibration — Output via 'out' pointer (USB or Bluetooth) ───

void calibrateSensor() {
  out->println(F(">>> CALIBRATING... <<<"));

  for (int i = 0; i < sensorNumber; i++) {
    Max_ADC[i] = 0;
    Min_ADC[i] = 1024;
  }

  int rotationDirections[][2] = {
    { -1, 1 },
    { 1, -1 },
    { 1, -1 },
    { -1, 1 }
  };

  for (int step = 0; step < 4; step++) {
    out->print(F("  Sweep "));
    out->print(step + 1);
    out->println(F("/4"));

    motor(base_speed * 0.4 * rotationDirections[step][0],
          base_speed * 0.4 * rotationDirections[step][1]);

    for (int sweep = 0; sweep < 500; sweep++) {
      for (int i = 0; i < sensorNumber; i++) {
        sensorADC[i] = analogRead(sensorPins[i]);
        Max_ADC[i] = max(Max_ADC[i], sensorADC[i]);
        Min_ADC[i] = min(Min_ADC[i], sensorADC[i]);
      }
    }
    motor(0, 0);
    delay(200);
  }

  for (int i = 0; i < sensorNumber; i++) {
    Reference_ADC[i] = (Max_ADC[i] + Min_ADC[i]) / 2.0;
    EEPROM.write(i, Reference_ADC[i] / 4);
    delay(5);
    EEPROM.write(i + sensorNumber, Max_ADC[i] / 4);
    delay(5);
    EEPROM.write(i + (sensorNumber * 2), Min_ADC[i] / 4);
    delay(5);
  }

  show_calibration();
  out->println(F(">>> CALIBRATION DONE <<<"));
}

void LoadCalibration() {
  Serial.println(F("Loading calibration..."));
  Serial.print(F("REF: "));
  for (int i = 0; i < sensorNumber; i++) {
    Reference_ADC[i] = EEPROM.read(i) * 4;
    Max_ADC[i] = EEPROM.read(i + sensorNumber) * 4;
    Min_ADC[i] = EEPROM.read(i + (sensorNumber * 2)) * 4;
    Serial.print(Reference_ADC[i]);
    Serial.print(F("\t"));
  }
  Serial.println();
}

void show_calibration() {
  out->println(F("--- Calibration ---"));
  out->print(F("MIN: "));
  for (int i = 0; i < sensorNumber; i++) {
    out->print(Min_ADC[i]); out->print(F("\t"));
  }
  out->println();
  out->print(F("MID: "));
  for (int i = 0; i < sensorNumber; i++) {
    out->print(Reference_ADC[i]); out->print(F("\t"));
  }
  out->println();
  out->print(F("MAX: "));
  for (int i = 0; i < sensorNumber; i++) {
    out->print(Max_ADC[i]); out->print(F("\t"));
  }
  out->println();
  out->println(F("-------------------"));
}
