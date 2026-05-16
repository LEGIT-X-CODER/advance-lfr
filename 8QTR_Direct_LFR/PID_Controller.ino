/*
  PID Controller — 8QTR Direct LFR (No OLED)
  Turn detection, intersection handling
  (Inverse toggle via 'I' serial command only — no auto-switch)
*/

//--- Detect turn direction from bitSensor patterns ---
void detectTurnDirection() {
  switch (bitSensor) {
    case 0b11111000:
    case 0b11110000:
    case 0b11111100:
    case 0b11100000:
      direction = "left";
      break;
    case 0b00011111:
    case 0b00001111:
    case 0b00111111:
    case 0b00000111:
      direction = "right";
      break;
  }
}

//--- Handle T-junction, cross intersection, stop point ---
void handleIntersection() {
  digitalWrite(led, HIGH);
  distance(5);
  read_black_line();

  while (bitSensor == 255) {
    stop();
    read_black_line();
  }

  if (bitSensor == 0) {
    direction = "right";
  } else {
    direction = "straight";
  }
  digitalWrite(led, LOW);
}

//--- Main PID Controller ---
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
    else if (bitSensor == 255) {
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
