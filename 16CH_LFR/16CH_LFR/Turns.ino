// ─── Turns — 16CH (center sensors: 7 and 8) ───

void turnRight(int L, int R) {
  while (sensorDigital[7] != 1) {  // center-left sensor detects line
    motor(L, -R);
    read_black_line();
    direction = "straight";
  }
}

void turnLeft(int L, int R) {
  while (sensorDigital[8] != 1) {  // center-right sensor detects line
    motor(-L, R);
    read_black_line();
    direction = "straight";
  }
}

void hard_stop() {
  while (1) motor(0, 0);
}

void stop() {
  motor(0, 0);
}

void distance_calibration(uint16_t test_time) {
  unsigned long startTime = millis();
  while (millis() - startTime < test_time) {
    motor(base_speed, base_speed);
  }
  motor(0, 0);
}

void distance(uint16_t dist) {
  int time_per_cm = test_time / measured_distance;
  unsigned long moveTime = dist * time_per_cm;
  unsigned long startTime = millis();

  while (millis() - startTime < moveTime) {
    motor(base_speed, base_speed);
  }
}
