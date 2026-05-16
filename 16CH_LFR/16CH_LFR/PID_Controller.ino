/*
  PID Controller — 16CH MUX LFR
  Turn detection via left/right sensor count (robust for 16 sensors)
  All-on = 65535 (0xFFFF) for 16 sensors
*/

// ─── Detect turn direction from sensor distribution ───
void detectTurnDirection() {
  // Count active sensors on left half (0-7) and right half (8-15)
  int leftCount = 0, rightCount = 0;
  for (int i = 0; i < 8; i++)  leftCount  += sensorDigital[i];
  for (int i = 8; i < 16; i++) rightCount += sensorDigital[i];

  // Strong left presence, weak right → left turn
  if (leftCount >= 5 && rightCount <= 1) {
    direction = "left";
  }
  // Strong right presence, weak left → right turn
  else if (rightCount >= 5 && leftCount <= 1) {
    direction = "right";
  }
}

// ─── Handle intersection (all sensors on) ───
void handleIntersection() {
  digitalWrite(led, HIGH);
  distance(5);
  read_black_line();

  // Wait while all sensors still on
  while (bitSensor == 65535UL) {
    stop();
    read_black_line();
  }

  if (bitSensor == 0) {
    direction = "right";  // dead end after intersection
  } else {
    direction = "straight";
  }
  digitalWrite(led, LOW);
}

// ─── Main PID Controller ───
void PID_Controller(int base_speed, int p, int d) {
  while (1) {
    read_black_line();

    detectTurnDirection();

    if (bitSensor == 0) {
      error = 0;
      if (direction != "straight") {
        delay(delay_before_turn);
        if (direction == "right") {
          turnRight(turnSpeed, turnSpeed);
        } else {
          turnLeft(turnSpeed, turnSpeed);
        }
      }
    }
    else if (bitSensor == 65535UL) {
      handleIntersection();
    }

    if (sumOnSensor > 0) line_position = sensorWight / sumOnSensor;
    error = center_position - line_position;

    derivative = error - previous_error;
    int right_motor_correction = base_speed + (error * p + derivative * d);
    int left_motor_correction = base_speed - (error * p + derivative * d);
    previous_error = error;

    motor(left_motor_correction, right_motor_correction);
  }
}
