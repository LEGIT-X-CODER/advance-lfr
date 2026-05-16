// ─── Calibration — 16CH MUX (OLED + Serial) ───

void calibrateSensor() {
  Serial.println(F(">>CAL"));
  u8g.firstPage();
  do {
    u8g.setFont(u8g_font_7x14B);
    u8g.drawStr(5, 35, "Calibrating...");
  } while (u8g.nextPage());

  for (int i = 0; i < sensorNumber; i++) { Max_ADC[i] = 0; Min_ADC[i] = 1024; }

  const int8_t rotDir[4][2] = { {-1,1}, {1,-1}, {1,-1}, {-1,1} };
  for (int step = 0; step < 4; step++) {
    Serial.print(step + 1); Serial.println(F("/4"));
    motor(base_speed * 0.4 * rotDir[step][0],
          base_speed * 0.4 * rotDir[step][1]);
    for (int sweep = 0; sweep < 500; sweep++) {
      for (int i = 0; i < sensorNumber; i++) {
        selectChannel(i); delayMicroseconds(10);
        sensorADC[i] = analogRead(SIG_PIN);
        if (sensorADC[i] > Max_ADC[i]) Max_ADC[i] = sensorADC[i];
        if (sensorADC[i] < Min_ADC[i]) Min_ADC[i] = sensorADC[i];
      }
    }
    motor(0, 0); delay(200);
  }

  for (int i = 0; i < sensorNumber; i++) {
    Reference_ADC[i] = (Max_ADC[i] + Min_ADC[i]) / 2;
    EEPROM.write(i,                    Reference_ADC[i] / 4); delay(5);
    EEPROM.write(i + sensorNumber,     Max_ADC[i] / 4);       delay(5);
    EEPROM.write(i + sensorNumber * 2, Min_ADC[i] / 4);       delay(5);
  }

  show_calibration();
  Serial.println(F(">>CAL OK"));
}

void LoadCalibration() {
  Serial.print(F("Cal:"));
  for (int i = 0; i < sensorNumber; i++) {
    Reference_ADC[i] = EEPROM.read(i) * 4;
    Max_ADC[i]       = EEPROM.read(i + sensorNumber) * 4;
    Min_ADC[i]       = EEPROM.read(i + sensorNumber * 2) * 4;
    Serial.print(Reference_ADC[i]); Serial.print(' ');
  }
  Serial.println();
}

void show_calibration() {
  // Serial dump — 3 rows
  Serial.print(F("MIN:")); for (int i=0;i<sensorNumber;i++){Serial.print(Min_ADC[i]);Serial.print(' ');} Serial.println();
  Serial.print(F("MID:")); for (int i=0;i<sensorNumber;i++){Serial.print(Reference_ADC[i]);Serial.print(' ');} Serial.println();
  Serial.print(F("MAX:")); for (int i=0;i<sensorNumber;i++){Serial.print(Max_ADC[i]);Serial.print(' ');} Serial.println();

  // OLED — show sensors 0 / 8 / 15 as samples
  while (1) {
    u8g.firstPage();
    do {
      u8g.setFont(u8g_font_7x14B);
      u8g.drawStr(15, 10, "MIN");
      u8g.drawStr(55, 10, "MID");
      u8g.drawStr(95, 10, "MAX");
      u8g.setFont(u8g_font_profont12);
      u8g.setPrintPos(15,25); u8g.print(Min_ADC[0]);
      u8g.setPrintPos(55,25); u8g.print(Reference_ADC[0]);
      u8g.setPrintPos(95,25); u8g.print(Max_ADC[0]);
      u8g.setPrintPos(15,40); u8g.print(Min_ADC[8]);
      u8g.setPrintPos(55,40); u8g.print(Reference_ADC[8]);
      u8g.setPrintPos(95,40); u8g.print(Max_ADC[8]);
      u8g.setPrintPos(15,55); u8g.print(Min_ADC[15]);
      u8g.setPrintPos(55,55); u8g.print(Reference_ADC[15]);
      u8g.setPrintPos(95,55); u8g.print(Max_ADC[15]);
    } while (u8g.nextPage());
    if (button(BUTTON_DOWN) == 1) return;
  }
}
