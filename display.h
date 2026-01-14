void Task_BUTTON(void *pv) {
  const int repeatDelay = 120;
  const int longPressMs = 2000;

  struct Btn {
    uint8_t pin;
    bool last;
    int hold;
    bool longSent;
  } btns[4] = {
    {BTN_UP, 1, 0, false},
    {BTN_DOWN, 1, 0, false},
    {BTN_ENTER, 1, 0, false},
    {BTN_BACK, 1, 0, false}
  };

  while (1) {
    for (int i = 0; i < 4; i++) {
      bool now = digitalRead(btns[i].pin);
      if (!now && btns[i].last) {
        btns[i].hold = 0;
        btns[i].longSent = false;
      }
      if (!now) {
        btns[i].hold += 30;
        if ((i == 0 || i == 1) && btns[i].hold >= repeatDelay) {
          BtnEvent ev = (i == 0) ? UP_HOLD : DOWN_HOLD;
          xQueueSend(btnQueue, &ev, 0);
          btns[i].hold = 0;
        }
        if (!btns[i].longSent && btns[i].hold >= longPressMs) {
          BtnEvent ev;
          if (i == 2) ev = ENTER_LONG;
          else if (i == 3) ev = BACK_LONG;
          else goto skip;
          xQueueSend(btnQueue, &ev, 0);
          btns[i].longSent = true;
        }
      }
      if (now && !btns[i].last) {
        if (!btns[i].longSent) {
          BtnEvent ev;
          if (i == 0) ev = UP_PRESS;
          else if (i == 1) ev = DOWN_PRESS;

          else if (i == 2) ev = ENTER_PRESS;
          else ev = BACK_PRESS;
          xQueueSend(btnQueue, &ev, 0);
        }
        btns[i].hold = 0;
        btns[i].longSent = false;
      }
skip:
      btns[i].last = now;
    }
    vTaskDelay(pdMS_TO_TICKS(30));
  }
}

void Task_UI(void *pv) {
  BtnEvent ev;
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("WiFi Scanner");
  delay(1000);
  mainMenu == MENU_WIFI;
  while (1) {
    if (xQueueReceive(btnQueue, &ev, 0)) {
      if (mainMenu == MENU_WIFI && uWiFi == INPUT_PASS) {
        if (ev == UP_PRESS || ev == UP_HOLD)charIndex = (charIndex + 1) % CHARSET_LEN;
        else if (ev == DOWN_PRESS || ev == DOWN_HOLD)charIndex = (charIndex - 1 + CHARSET_LEN) % CHARSET_LEN;
        else if (ev == ENTER_PRESS && passIndex < MAX_PASS)password[passIndex++] = charset[charIndex];
        else if (ev == BACK_PRESS && passIndex > 0) {
          passIndex--;
          password[passIndex] = 0;
        }
        else if (ev == ENTER_LONG) {
          lcd.clear();
          uWiFi = CONNECTING;
          WiFi.begin(selectedSSID.c_str(), password);
        }
        else if (ev == BACK_LONG) {
          lcd.clear();
          uWiFi = SCAN_WIFI;
        }
      } else {
        if (ev == BACK_PRESS) {
          mainMenu = (MainMenu)((mainMenu + 1) % 3);
          lcd.clear();
        }
        if (mainMenu == MENU_WIFI && uWiFi == SCAN_WIFI && !wifiScanning) {
          if ((ev == UP_PRESS || ev == UP_HOLD) && ssidIndex > 0)
            ssidIndex--;
          else if ((ev == DOWN_PRESS || ev == DOWN_HOLD) && ssidIndex < ssidCount - 1)
            ssidIndex++;
          else if (ev == ENTER_PRESS && ssidCount > 0) {
            uWiFi = INPUT_PASS;
            selectedSSID = ssidList[ssidIndex];
            passIndex = 0;
            charIndex = 0;
            memset(password, 0, sizeof(password));
            lcd.clear();
          }
        }
        if (mainMenu == MENU_MLX) {
          if (ev == UP_PRESS || ev == UP_HOLD) {
            cutoffTemp += 1.0;
            if (cutoffTemp > 120) cutoffTemp = 120;
          }
          if (ev == DOWN_PRESS || ev == DOWN_HOLD) {
            cutoffTemp -= 1.0;
            if (cutoffTemp < 10) cutoffTemp = 10;
          }
        }
      }
    }
    if (mainMenu == MENU_WIFI) {
      if (uWiFi == SCAN_WIFI) {
        lcd.setCursor(0, 0); lcd.print("Select WiFi     ");
        lcd.setCursor(0, 1);
        wifiScanning ? lcd.print("Scanning...    ") : lcd.print(ssidList[ssidIndex] + "     ");
        if (wifiConnected) {
          lcd.setCursor(0, 2); lcd.print("Connected:");
          //          lcd.setCursor(0, 3); lcd.print("                ");
          lcd.setCursor(0, 3); lcd.print(connectedSSID);
        } else {
          lcd.setCursor(0, 2); lcd.print("Disconnected    ");
          lcd.setCursor(0, 3); lcd.print("                ");
        }
      } else if (uWiFi == INPUT_PASS) {
        lcd.setCursor(0, 0); lcd.print(selectedSSID);
        lcd.setCursor(0, 1); lcd.print("Password           ");
        lcd.setCursor(0, 2);
        for (int i = 0; i < 16; i++) {
          if (i < passIndex) lcd.print(password[i]);
          else if (i == passIndex) lcd.print(charset[charIndex]);
          else lcd.print('_');
        }
      } else if (uWiFi == CONNECTING) {
        lcd.setCursor(0, 0); lcd.print("Connecting... ");
        lcd.setCursor(0, 1); lcd.print(ssidList[ssidIndex] + "    ");
        lcd.setCursor(0, 2); lcd.print("Please wait    ");
        lcd.setCursor(0, 3); lcd.print("                ");
      }
    } else if (mainMenu == MENU_PZEM) {
      if (remainH >= 0) {
        lcd.setCursor(0, 3); lcd.print("Remain Time: "); lcd.print(remainH); lcd.print("H"); lcd.print(remainM); lcd.print("M");
      } else {
        lcd.setCursor(0, 3); lcd.print("Remain Time: "); lcd.print("--:--"); lcd.print("  ");
      }
      lcd.setCursor(0, 0); lcd.print("Voltage: ");    lcd.setCursor(9, 0); lcd.print(PZEMVoltage, 2); lcd.print("  ");
      lcd.setCursor(0, 1); lcd.print("Current: ");    lcd.setCursor(9, 1); lcd.print(PZEMCurrent, 3); lcd.print("  ");
      lcd.setCursor(0, 2); lcd.print("SOC (Ah): ");   lcd.setCursor(9, 2); lcd.print(socVolt(PZEMVoltage), 2); lcd.print("%"); lcd.print("  ");
    } else if (mainMenu == MENU_MLX) {
      lcd.setCursor(0, 0); lcd.print("Temp: ");       lcd.setCursor(6, 0); lcd.print(calibratedObject, 2); lcd.print("C  ");
      lcd.setCursor(0, 2); lcd.print("overheating: "); lcd.print(cutoffTemp, 1); lcd.print("C  ");
      if (calibratedObject >= cutoffTemp) {
        fanState = true;
        peltier(120);
      } else {
        fanState = false;
        peltier(0);
      }
    }
    vTaskDelay(pdMS_TO_TICKS(120));
  }
}
