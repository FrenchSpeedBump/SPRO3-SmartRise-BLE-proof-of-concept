#pragma once

//#include "BleScanner.hpp"
#include <string.h>
#include "Beacon.hpp"
#include "HttpServer.hpp"
#include "storage/ConfigStorage.hpp"
#include "i2c_bus.h"
#include "ssd1306.h"
#include "pico/stdlib.h"

enum class Mode
{
    SETUP,
    BEACON
};

class SmartRise
{
private: 
    int counter;
    static constexpr uint BUTTON_PIN = 10;
    bool previousButtonState = false;
    uint32_t lastPressTime=0;
    Mode currentMode= Mode::BEACON;
    Beacon beacon;
    HttpServer httpServer;
    hw::I2cBus bus;
    hw::Ssd1306 display;

public:
    SmartRise();

    void initialise();
    void update();
    void switchMode();
    void displayMsg(const std::string& msg,const std::string& info,const std::string& detail);
};