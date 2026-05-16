// ─── Motor Control — PWM Directly on Direction Pins ───
// Uses global 'out' pointer for output

void motor(int LPWM, int RPWM) {
  LPWM = constrain(LPWM, -255, 255);
  RPWM = constrain(RPWM, -255, 255);

  if (LPWM > 0) {
    analogWrite(left_motor_forward, abs(LPWM));
    analogWrite(left_motor_backward, 0);
  } else if (LPWM < 0) {
    analogWrite(left_motor_forward, 0);
    analogWrite(left_motor_backward, abs(LPWM));
  } else {
    analogWrite(left_motor_forward, 0);
    analogWrite(left_motor_backward, 0);
  }

  if (RPWM > 0) {
    analogWrite(right_motor_forward, abs(RPWM));
    analogWrite(right_motor_backward, 0);
  } else if (RPWM < 0) {
    analogWrite(right_motor_forward, 0);
    analogWrite(right_motor_backward, abs(RPWM));
  } else {
    analogWrite(right_motor_forward, 0);
    analogWrite(right_motor_backward, 0);
  }
}

void motor_test() {
  out->println(F("Motor Test: Forward 3s..."));
  motor(250, 250);
  digitalWrite(led, HIGH);
  delay(3000);
  motor(0, 0);
  digitalWrite(led, LOW);
  out->println(F("Motor Test: Done."));
}
