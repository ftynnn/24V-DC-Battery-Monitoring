void setShunt(uint8_t slaveAddr) {

  static uint8_t functionCode = 0x06;
  static uint16_t registerAddr = 0x0003;

  uint16_t crc = 0xFFFF;
  crc = crc16_update(crc, slaveAddr);
  crc = crc16_update(crc, functionCode);
  crc = crc16_update(crc, highByte(registerAddr));
  crc = crc16_update(crc, lowByte(registerAddr));
  crc = crc16_update(crc, highByte(NewshuntAddr));
  crc = crc16_update(crc, lowByte(NewshuntAddr));

  Serial.println("Setting PZEM Shunt...");

  ModbusSerial.write(slaveAddr);
  ModbusSerial.write(functionCode);
  ModbusSerial.write(highByte(registerAddr));
  ModbusSerial.write(lowByte(registerAddr));
  ModbusSerial.write(highByte(NewshuntAddr));
  ModbusSerial.write(lowByte(NewshuntAddr));
  ModbusSerial.write(lowByte(crc));
  ModbusSerial.write(highByte(crc));

  delay(100);
  while (ModbusSerial.available()) {
    Serial.print(ModbusSerial.read(), HEX);
    Serial.print(" ");
  }
  Serial.println();
}

void setPzem() {
  ModbusSerial.begin(MODBUS_BAUD, SERIAL_8N2, RX_PIN, TX_PIN);
  node.begin(PZEM_SLAVE_ID, ModbusSerial);
  delay(500);
  setShunt(PZEM_SLAVE_ID);
  delay(500);
}

float socVolt(float v) {
  float soc = (v - batEmpty) / (batFull - batEmpty);
  soc = constrain(soc, 0, 1);
  return soc * 100.0;
}

float ahFromVolt(float v) {
  return (socVolt(v) / 100.0) * batCapAh;
}

void correctSOC(float v) {
  float ahVolt = ahFromVolt(v);
  float error = ahVolt - remainingAh;

  remainingAh += error * 0.05;
  remainingAh = constrain(remainingAh, 0, batCapAh);
  usedAh = batCapAh - remainingAh;
}

void Task_PZEM(void *param) {
  while (1) {
    uint8_t result;
    result = node.readInputRegisters(0x0000, 6);
    if (result == node.ku8MBSuccess) {
      uint32_t temp32;
      PZEMVoltage = (node.getResponseBuffer(0x0000) / 100.0) * VOLTAGE_CAL;
      PZEMCurrent = (node.getResponseBuffer(0x0001) / 100.0) * CURRENT_CAL;
      temp32 = ((uint32_t)node.getResponseBuffer(0x0003) << 16) | node.getResponseBuffer(0x0002);
      PZEMPower = temp32 / 10.0;
      temp32 = ((uint32_t)node.getResponseBuffer(0x0005) << 16) | node.getResponseBuffer(0x0004);
      PZEMEnergy = temp32;

      unsigned long now = millis();
      float dtHour = (now - lastMillis) / 3600000.0;
      lastMillis = now;
      usedAh += (PZEMCurrent * 100) * dtHour;
      if (usedAh < 0) usedAh = 0;
      if (usedAh > batCapAh) usedAh = batCapAh;
      remainingAh = batCapAh - usedAh;
      remainingAh = ahFromVolt(PZEMVoltage);
      usedAh = batCapAh - remainingAh;
      correctSOC(PZEMVoltage);

      if (PZEMCurrent > 0.1) {
        remainingHour = remainingAh / PZEMCurrent;
        remainH = (int)remainingHour;
        remainM = (remainingHour - remainH) * 60;
      } else {
        remainH = -1; // beban dilepas
      }

      //      Serial.print("V: "); Serial.print(PZEMVoltage, 2); Serial.print(" V |");
      //      Serial.print("I: "); Serial.print(PZEMCurrent, 3); Serial.print(" A |");
      //      Serial.print("P: "); Serial.print(PZEMPower, 1); Serial.print(" W |");
      //      Serial.print("E: "); Serial.print(PZEMEnergy, 0); Serial.println(" Wh");
      //      Serial.print("Used Ah: "); Serial.print(usedAh); Serial.print("Ah   ");
      //      Serial.print("Remain Ah: "); Serial.print(remainingAh, 2); Serial.println(" Ah");
      //      Serial.print("SOC (Ah): "); Serial.print(socVolt(PZEMVoltage), 2);    Serial.println(" %");
      //      Serial.print("Remain Time: ");
      //      if (remainH >= 0) {
      //        Serial.print(remainH); Serial.print(" Hours ");
      //        Serial.print(remainM); Serial.print(" Minutes");
      //      } else {
      //        Serial.println("--:--");
      //      }

    } else {
      Serial.printf("Failed to read PZEM. Error Code: 0x%X\n", result);
    }

    vTaskDelay(pdMS_TO_TICKS(500));
  }
}
