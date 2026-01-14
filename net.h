void testConnectionAPI() {
  Serial.println("\nTesting API connection...");

  HTTPClient http;

  String testUrl = String(serverUrl) + "?action=test";
  http.begin(testUrl);
  int httpCode = http.GET();
  Serial.print("GET Test status: ");
  Serial.println(httpCode);

  if (httpCode == 200) {
    String response = http.getString();
    Serial.println("Response: " + response);
    Serial.println("✅ API is ready!");
  } else if (httpCode == 302) {
    Serial.println("❌ NEED AUTHORIZATION!");
    Serial.println("Open this URL in browser and click 'Allow':");
    Serial.println(testUrl);
  } else {
    Serial.println("❌ Connection failed");
  }
  http.end();
}

void Task_WiFi_SCAN(void *pv) {
  WiFi.mode(WIFI_STA);
  while (1) {
    int n = WiFi.scanNetworks();
    ssidCount = min(n, 10);
    for (int i = 0; i < ssidCount; i++) {
      ssidList[i] = WiFi.SSID(i);
    }
    Serial.println("[WiFi] Scan selesai");
    vTaskDelay(pdMS_TO_TICKS(5000));
  }
}

void Task_WiFi_CONNECTION(void *pv) {
  int timer = 0;
  while (1) {
    if (uWiFi == CONNECTING) {
      Serial.println("[WiFi] Connecting...");
      Serial.print("SSID: "); Serial.println(ssidList[ssidIndex]);
      Serial.print("PASSWORD: "); Serial.println(password);
      if (WiFi.status() == WL_CONNECTED) {
        lcd.clear();
        connectedSSID = selectedSSID;
        uWiFi = SCAN_WIFI;
        timer = 0;
        wifiConnected = true;
        Serial.println("[WiFi] Connected");
      } else {
        timer++;
        if (timer >= 100) {
          WiFi.disconnect();
          uWiFi = INPUT_PASS;
          memset(password, 0, sizeof(password));
          passIndex = 0;
          timer = 0;
          Serial.println("[WiFi] Timeout");
        }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

void Task_SEND_DATA(void *pv) {
  unsigned long lastSendTime = 0;
  while (1) {
    if (wifiConnected) {
      //      if (millis() - lastSendTime >= SEND_INTERVAL) {
      //        lastSendTime = millis();
      HTTPClient http;

      String fullUrl = String(serverUrl) + "?action=saveData";
      http.begin(fullUrl);
      http.addHeader("Content-Type", "application/json");

      StaticJsonDocument<256> doc;
      doc["voltage"] = PZEMVoltage;
      doc["current"] = PZEMCurrent;
      doc["temperature"] = calibratedObject;
      doc["battery"] = socVolt(PZEMVoltage);
      doc["remaining_time"] = (int)remainingHour;
      doc["fan_status"] = fanState ? "ON" : "OFF";
      doc["temp_limit"] = cutoffTemp;

      String jsonData;
      serializeJson(doc, jsonData);

      Serial.println("\n📤 Sending: " + jsonData);
      Serial.println("URL: " + fullUrl);

      int httpCode = http.POST(jsonData);

      Serial.print("POST Status: ");
      Serial.println(httpCode);

      if (httpCode == 200) {
        String response = http.getString();
        Serial.println("✅ Success! Response: " + response);
        StaticJsonDocument<256> respDoc;
        DeserializationError error = deserializeJson(respDoc, response);
        if (!error) {
          const char* status = respDoc["status"];
          const char* message = respDoc["message"];
          Serial.print("Status: ");
          Serial.println(status);
          Serial.print("Message: ");
          Serial.println(message);
        }
      } else if (httpCode == 302) {
        Serial.println("❌ AUTHORIZATION REQUIRED!");
        Serial.println("Please open this URL in browser and authorize:");
        String authUrl = String(serverUrl) + "?action=test";
        Serial.println(authUrl);
      } else {
        Serial.print("❌ Error code: ");
        Serial.println(httpCode);
        if (httpCode > 0) {
          String response = http.getString();
          Serial.println("Error response: " + response);
        }
      }
      http.end();
    }
    vTaskDelay(pdMS_TO_TICKS(100));
    //    }
  }
}
