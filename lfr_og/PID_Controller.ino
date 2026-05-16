void PID_Controller(int base_speed, int p, int d) {
  previous_error = 0;

  while (1) {
    read_black_line();

    // ============ DEAD END DETECTION ============
    // No sensors see the line — could be dead end or line lost
    if (sumOnSensor == 0) {
      // Drive forward briefly to confirm it's not just a gap
      motor(base_speed, base_speed);
      delay(delay_before_turn);
      read_black_line();

      if (sumOnSensor == 0) {
        // Confirmed dead end — U-turn
        Serial.println(F("NODE: Dead End -> U-Turn"));
        uTurn(turnSpeed);
      }
      continue;
    }

    // ============ JUNCTION DETECTION ============
    // Check if outer sensors are active (indicates a junction branch)
    bool leftDetected = (sensorDigital[0] == 1 || sensorDigital[1] == 1);
    bool rightDetected = (sensorDigital[6] == 1 || sensorDigital[7] == 1);

    // Only treat as junction if outer sensors are active AND enough total sensors
    // (prevents sharp curves from being misread as junctions)
    if ((leftDetected || rightDetected) && sumOnSensor >= 4) {

      // Remember what paths we detected BEFORE overshooting
      bool hadLeft = leftDetected;
      bool hadRight = rightDetected;

      // ============ OVERSHOOT PHASE ============
      // Drive straight to pass the junction node
      motor(base_speed, base_speed);
      delay(delay_before_turn);

      // ============ CLASSIFICATION PHASE ============
      // Re-read sensors AFTER passing the junction
      read_black_line();

      // --- STOP / FINISH LINE ---
      // All sensors still active after overshoot = thick line = finish
      if (sumOnSensor >= 7) {
        Serial.println(F("NODE: Finish Line -> STOP"));
        motor(0, 0);
        return;  // exit PID controller
      }

      // Check what's available after the overshoot
      bool straightAvailable = (sumOnSensor > 0);

      // --- CLASSIFY AND DECIDE ---
      if (!straightAvailable) {
        // No straight path after overshoot
        if (hadLeft && hadRight) {
          // T-junction (left + right, no straight)
          Serial.println(F("NODE: T-Junction"));
          executeTurnByPriority(hadLeft, hadRight, false);
        } else if (hadLeft) {
          // Pure left turn (only left path)
          Serial.println(F("NODE: Left Turn"));
          turnLeft(turnSpeed, turnSpeed);
        } else if (hadRight) {
          // Pure right turn (only right path)
          Serial.println(F("NODE: Right Turn"));
          turnRight(turnSpeed, turnSpeed);
        }
      } else {
        // Straight path exists after overshoot
        if (hadLeft && hadRight) {
          // Cross / + junction (all 3 paths)
          Serial.println(F("NODE: Cross (+)"));
          executeTurnByPriority(hadLeft, hadRight, true);
        } else if (hadLeft) {
          // Left-T (left + straight available)
          Serial.println(F("NODE: Left-T"));
          executeTurnByPriority(hadLeft, false, true);
        } else if (hadRight) {
          // Right-T (right + straight available)
          Serial.println(F("NODE: Right-T"));
          executeTurnByPriority(false, hadRight, true);
        }
        // else: just a wide line section, continue PID normally
      }
      continue;
    }

    // ============ NORMAL PID LINE FOLLOWING ============
    if (sumOnSensor > 0) line_position = (float)sensorWight / sumOnSensor;
    error = center_position - line_position;

    derivative = error - previous_error;
    int right_motor_correction = base_speed + (error * p + derivative * d);
    int left_motor_correction = base_speed - (error * p + derivative * d);
    previous_error = error;

    motor(left_motor_correction, right_motor_correction);
  }
}

// Decide which direction to turn based on turnPriority setting
// and which paths are available
void executeTurnByPriority(bool leftAvailable, bool rightAvailable, bool straightAvailable) {
  if (turnPriority == 0) {
    // Left-first: L > S > R
    if (leftAvailable) {
      turnLeft(turnSpeed, turnSpeed);
    } else if (straightAvailable) {
      // do nothing — bot is already on the straight line after overshoot
    } else if (rightAvailable) {
      turnRight(turnSpeed, turnSpeed);
    }
  } else if (turnPriority == 1) {
    // Right-first: R > S > L
    if (rightAvailable) {
      turnRight(turnSpeed, turnSpeed);
    } else if (straightAvailable) {
      // do nothing
    } else if (leftAvailable) {
      turnLeft(turnSpeed, turnSpeed);
    }
  } else {
    // Straight-first: S > L > R
    if (straightAvailable) {
      // do nothing
    } else if (leftAvailable) {
      turnLeft(turnSpeed, turnSpeed);
    } else if (rightAvailable) {
      turnRight(turnSpeed, turnSpeed);
    }
  }
}
