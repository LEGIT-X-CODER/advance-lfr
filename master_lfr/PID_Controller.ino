/*
  Enhanced PID Controller — Master LFR
  Base: Part-10c's clean PID (correct sumOnSensor > 0 guard)
  Added: Part-08's turn detection, intersection handling, inverse toggle
  Improved: No goto, clean helper functions, structured flow
*/

//--- Helper: Detect turn direction from bitSensor patterns ---
void detectTurnDirection() {
  switch (bitSensor) {
    // Left side heavy detection — upcoming left turn
    case 0b11111000:
    case 0b11110000:
    case 0b11111100:
    case 0b11100000:
      direction = "left";
      break;
    // Right side heavy detection — upcoming right turn
    case 0b00011111:
    case 0b00001111:
    case 0b00111111:
    case 0b00000111:
      direction = "right";
      break;
    // Default: don't change direction (preserve last detected)
  }
}

//--- Helper: Check for inverse marker pattern ---
bool isInverseMarker() {
  return (bitSensor == 207 || bitSensor == 231 || bitSensor == 239 ||
          bitSensor == 247 || bitSensor == 243);
}

//--- Helper: Handle T-junction, cross intersection, and stop point ---
void handleIntersection() {
  digitalWrite(led, HIGH);  // LED on when all black
  distance(5);              // Move 5cm forward to look ahead
  read_black_line();        // Read sensors after moving

  // If still all black → stop point
  while (bitSensor == 255) {
    stop();
    read_black_line();  // Keep checking until something changes
  }

  // Decide what to do after the all-black zone
  if (bitSensor == 0) {
    // All white after all-black → T-intersection, turn right by default
    direction = "right";
  } else {
    // Some sensors active → cross intersection, go straight
    direction = "straight";
  }
  digitalWrite(led, LOW);
}

//--- Main PID Controller with Turn Handling ---
void PID_Controller(int base_speed, int p, int d) {
  while (1) {
    read_black_line();

    // --- Inverse marker detection (from Part-08) ---
    if (isInverseMarker()) {
      inverseON = !inverseON;
      digitalWrite(led, inverseON);
      continue;  // Skip PID for this cycle, re-read with new inverse state
    }

    // --- Turn detection (from Part-08) ---
    detectTurnDirection();

    // --- All white: execute pending turn ---
    if (bitSensor == 0) {
      error = 0;  // Reset error to avoid PID drift during turn
      if (direction != "straight") {
        delay(delay_before_turn);  // Let robot roll forward to align wheels with turn point

        if (direction == "right") {
          turnRight(turnSpeed, turnSpeed);
        } else {
          turnLeft(turnSpeed, turnSpeed);
        }
      }
    }
    // --- All black: intersection/stop handling ---
    else if (bitSensor == 255) {
      handleIntersection();
    }

    // --- PID Calculation (from Part-10c, correct guard) ---
    if (sumOnSensor > 0) line_position = sensorWight / sumOnSensor;
    error = center_position - line_position;

    derivative = error - previous_error;
    int right_motor_correction = base_speed + (error * p + derivative * d);
    int left_motor_correction = base_speed - (error * p + derivative * d);
    previous_error = error;

    // Drive motors according to PID value
    motor(left_motor_correction, right_motor_correction);
  }
}
