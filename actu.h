void setActu() {
  pinMode(pelti1, OUTPUT);
  pinMode(pelti2, OUTPUT);
  pinMode(BTN_UP, INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);
  pinMode(BTN_ENTER, INPUT_PULLUP);
  pinMode(BTN_BACK, INPUT_PULLUP);
}

void peltier(int a) {
  analogWrite(pelti1, 0);
  analogWrite(pelti2, a);
  delay(5);
}
