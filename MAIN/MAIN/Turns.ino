// ─── Turns — 16CH (center sensors: 7 and 8) ───

void turnRight(int L, int R) {
  while (sensorDigital[7] != 1) {
    motor(L, -R);
    read_black_line();
  }
}

void turnLeft(int L, int R) {
  while (sensorDigital[8] != 1) {
    motor(-L, R);
    read_black_line();
  }
}

void hard_stop() { while (1) motor(0, 0); }
void stop()      { motor(0, 0); }

void distance_calibration(uint16_t t) {
  unsigned long start = millis();
  while (millis() - start < t) motor(base_speed, base_speed);
  motor(0, 0);
}

void distance(uint16_t dist) {
  int time_per_cm = test_time / measured_distance;
  unsigned long moveTime = (unsigned long)dist * time_per_cm;
  unsigned long start = millis();
  while (millis() - start < moveTime) motor(base_speed, base_speed);
}
