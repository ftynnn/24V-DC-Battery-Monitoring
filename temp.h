void setMlx() {
  while (!Serial);
  Serial.println("Adafruit MLX90614 test");
  if (!mlx.begin()) {
    Serial.println("Error connecting to MLX sensor. Check wiring.");
    while (1);
  };

  //  Serial.print("Current emissivity = "); Serial.println(mlx.readEmissivity());
  //  Serial.print("Setting emissivity = "); Serial.println(new_emissivity);
  mlx.writeEmissivity(new_emissivity);
  //  Serial.print("New emissivity = "); Serial.println(mlx.readEmissivity());

  delay(500);
  Serial.println("Waiting...");
}

float objectTemp() {
  float rawTemp = mlx.readObjectTempC();
  float calibratedTemp = rawTemp + calibration_offset;
  return calibratedTemp;
}

void Task_TEMP(void *param) {
  while (1) {
    ambient = mlx.readAmbientTempC();
    calibratedObject = objectTemp();

    //    Serial.print("Ambient = "); Serial.print(ambient); Serial.print("°C\t");
    //    Serial.print("Object (Calibrated) = "); Serial.print(calibratedObject); Serial.println("°C");
    //    Serial.println("================================");


    vTaskDelay(pdMS_TO_TICKS(100));
  }
}
