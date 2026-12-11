#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <Arduino.h>

void web_server_init();
void web_server_loop();

// Shared battery ADC reader — defined in main.cpp
int read_battery_percentage();

#endif