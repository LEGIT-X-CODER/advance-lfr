void turnRight(int L, int R) {
  // Spin right until center-right sensor (sensor 4) detects the line
  while (sensorDigital[4] != 1) {
    motor(L, -R);
    read_black_line();
  }
  // Brake to kill momentum and prevent overturning
  motor(0, 0);
  delay(30);
}

void turnLeft(int L, int R) {
  // Spin left until center-left sensor (sensor 3) detects the line
  while (sensorDigital[3] != 1) {
    motor(-L, R);
    read_black_line();
  }
  // Brake to kill momentum and prevent overturning
  motor(0, 0);
  delay(30);
}

void uTurn(int speed) {
  // Spin 180° (always spins left) until center sensor re-acquires line
  // First: spin away from any residual line reading
  unsigned long startTime = millis();
  while (millis() - startTime < 300) {
    motor(-speed, speed);
    read_black_line();
  }
  // Then: keep spinning until center sensor finds the line again
  while (sensorDigital[3] != 1 && sensorDigital[4] != 1) {
    motor(-speed, speed);
    read_black_line();
  }
  // Brake to kill momentum
  motor(0, 0);
  delay(30);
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
    motor(base_speed, base_speed);  //forward movement
  }
  motor(0, 0);  //stop after completing the measured distance.
}

void distance(uint16_t dist) {
  int time_per_cm = test_time / measured_distance;
  unsigned long moveTime = dist * time_per_cm;
  unsigned long startTime = millis();

  while (millis() - startTime < moveTime) {
    motor(base_speed, base_speed);  //forward movement
  }
}
