#include "TemperatureManager.h"
#include "config.h"
#include <Arduino.h>
#include <Wire.h>

void TemperatureManager::Connect()
{
    Wire.begin(Config::PIN_I2C_SDA, Config::PIN_I2C_SCL);

    if (!sensor.begin(&Wire, 0, Config::AHT20_I2CADDR)) return;
    
    connected = true;
    delay(20);
}


float TemperatureManager::Read()
{
    if(!isConnected()) return NAN;
    
    sensors_event_t humidity, temp;
    if (!sensor.getEvent(&humidity, &temp)) return NAN;
    
    return temp.temperature;
}

bool TemperatureManager::isConnected() {
    return connected;
}
