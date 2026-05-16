// ─── Sensor Reading — 14CH via MUX ───

void selectChannel(int channel) {
  digitalWrite(S0, bitRead(channel, 0));
  digitalWrite(S1, bitRead(channel, 1));
  digitalWrite(S2, bitRead(channel, 2));
  digitalWrite(S3, bitRead(channel, 3));
}

void read_black_line() {
  sumOnSensor = 0;
  sensorWight = 0;
  bitSensor = 0;
  for (int i = 0; i < sensorNumber; i++) {
    selectChannel(i);
    delayMicroseconds(20);
    sensorADC[i] = analogRead(SIG_PIN);
    if (sensorADC[i] > Reference_ADC[i]) {
      sensorDigital[i] = (inverseON == 0) ? 1 : 0;
    } else {
      sensorDigital[i] = (inverseON == 0) ? 0 : 1;
    }
    sumOnSensor += sensorDigital[i];
    sensorWight += sensorDigital[i] * WeightValue[i];
    bitSensor += sensorDigital[i] * bitWeight[(sensorNumber - 1) - i];
  }
}

// ─── Serial print functions ───
void print_analog_values() {
  out->print(F("A:"));
  for (int i = 0; i < sensorNumber; i++) {
    selectChannel(i); delayMicroseconds(20);
    sensorADC[i] = analogRead(SIG_PIN);
    out->print(sensorADC[i]); out->print(F(" "));
  }
  out->println();
}

void print_digital_values() {
  read_black_line();
  out->print(F("D:"));
  for (int i = 0; i < sensorNumber; i++) out->print(sensorDigital[i]);
  out->print(F(" B:")); out->print(bitSensor);
  out->print(F(" I:")); out->println(inverseON ? "ON" : "OFF");
}

// ─── OLED Analog View (bar graph) ───
void analog_value_oled() {
  while (1) {
    for (int i = 0; i < sensorNumber; i++) {
      selectChannel(i); delayMicroseconds(20);
      sensorADC[i] = analogRead(SIG_PIN);
    }
    u8g.firstPage();
    do {
      u8g.setFont(u8g_font_profont12);
      u8g.drawStr(25, 10, "Analog View");
      int barW = 7, startX = 8, maxH = 45, baseY = 62;
      for (int i = 0; i < sensorNumber; i++) {
        int x = startX + i * 8;
        int h = map(sensorADC[i], 0, 1023, 0, maxH);
        u8g.drawFrame(x, baseY - maxH, barW, maxH);
        if (h > 0) u8g.drawBox(x, baseY - h, barW, h);
      }
    } while (u8g.nextPage());
    if (button(BUTTON_DOWN) == 1) return;
  }
}

// ─── OLED Digital View ───
void digital_value_oled() {
  while (1) {
    read_black_line();
    String invState = inverseON ? "Inv:ON" : "Inv:OFF";
    u8g.firstPage();
    do {
      u8g.setFont(u8g_font_profont12);
      u8g.drawStr(20, 10, "Digital View");
      u8g.setPrintPos(70, 10);
      u8g.print(invState);
      // Draw 14 sensor boxes
      int boxW = 7, startX = 8, y = 25, boxH = 18;
      for (int i = 0; i < sensorNumber; i++) {
        int x = startX + i * 8;
        if (sensorDigital[i]) u8g.drawBox(x, y, boxW, boxH);
        else u8g.drawFrame(x, y, boxW, boxH);
      }
      u8g.setFont(u8g_font_profont12);
      u8g.setPrintPos(5, 58);
      u8g.print("Bit:");
      u8g.print(bitSensor);
      u8g.setPrintPos(75, 58);
      u8g.print("S:");
      u8g.print(sumOnSensor);
    } while (u8g.nextPage());
    if (button(BUTTON_DOWN) == 1) return;
  }
}
