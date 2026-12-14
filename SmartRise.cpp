#include <stdio.h>
#include <SmartRise.hpp>
#include <wifi_config.h>
#include <pico/cyw43_arch.h> //CYW43 is the wireless chip of our picoW so its needed to access wireless functions
#include "lwip/netif.h"      //these two are needed for knowing the pico ip
#include "lwip/ip4_addr.h"

constexpr uint32_t SDA_PIN = 4;
constexpr uint32_t SCL_PIN = 5;
constexpr uint32_t I2C_BAUDRATE = 400000;

SmartRise::SmartRise() : counter(0), bus(i2c0, SDA_PIN, SCL_PIN, I2C_BAUDRATE), display(bus)
{
}

void SmartRise::initialise()
{
    gpio_init(BUTTON_PIN);
    gpio_set_dir(BUTTON_PIN, GPIO_IN);
    gpio_pull_down(BUTTON_PIN);
    printf("SmartRise initialized\n");

    // init the chip thingy that does bluetotth and wifi
    if (cyw43_arch_init()) // initialize the wireless chip 0 success 1 failiue if(1) failed
    {
        printf("CYW43 init failed\n");
        return;
    }

    currentMode = Mode::BEACON;
    BeaconConfig config=ConfigStorage::load();
    displayMsg("BEACON","SmartRise_"+std::to_string(config.major)+"_"+std::to_string(config.minor),":)");
    beacon.startAdvertising(); // this turns on bt advertisement
    // scanner.initialise();
    // scanner.startScan();
}
void SmartRise::update()
{
    //counter++;
    // printf("Uptime: %d s\n",counter);
    // scanner.update();
    if (currentMode == Mode::SETUP)
    {
        BeaconConfig config;

        if (httpServer.getPendingConfig(config))
        {
            printf("Saving Major: %u\n", config.major);
            printf("Saving Minor: %u\n", config.minor);

            if (ConfigStorage::save(config))
            {
                printf("Configuration saved!\n");
                displayMsg("CONFIG SAVED","","8D");
            }
            else
            {
                printf("Configuration save failed!\n");
                displayMsg("SAVE FAILED","",":D");
            }
        }
    }
    bool currentState = gpio_get(BUTTON_PIN);
    if (currentState && !previousButtonState)
    {
        uint32_t now = to_ms_since_boot(get_absolute_time());
        if (now - lastPressTime > 200)
        {
            lastPressTime = now;
            switchMode();
        }
    }
    previousButtonState = currentState;
}
void SmartRise::switchMode()
{
    if (currentMode == Mode::BEACON)
    {
        currentMode = Mode::SETUP;
        beacon.stopAdvertising();
        displayMsg("SETUP","Connecting to WIFI",":|");
        printf("Switching to setup mode.\n");

        cyw43_arch_enable_sta_mode(); // this turns on wifi
        int result = cyw43_arch_wifi_connect_timeout_ms(
            WIFI_SSID,
            WIFI_PASSWORD,
            CYW43_AUTH_WPA2_AES_PSK,
            30000);
        if (result == 0)
        {
            printf("Wifi connected to %s\n", WIFI_SSID);
            const ip4_addr_t *ip = netif_ip4_addr(netif_default);
            std::string ipAddress=ip4addr_ntoa(ip);
            if(httpServer.start())
            {
                printf("Pico W IP: %s\n", ipAddress.c_str());
                displayMsg("SETUP","Pico listening on:",ipAddress+":80");
            }
            else
            {
                printf("HTTP Server start failed.");
                displayMsg("SETUP","HTTP server failed:","to start @:(");
                switchMode();
            }
            
        }
        else
        {
            printf("Wifi connection failed: %d\n", result);
            displayMsg("Failed to connect to admin wifi.","Switching to Beacon mode.",":0");
            switchMode();
        }
    }
    else
    {
        currentMode = Mode::BEACON;
        printf("Switching to beacon mode.\n");
        BeaconConfig config=ConfigStorage::load();
        displayMsg("BEACON","SmartRise_"+std::to_string(config.major)+"_"+std::to_string(config.minor),":)");
        httpServer.stop();
        cyw43_arch_disable_sta_mode();
        beacon.startAdvertising(); // this turns on bt advertisement
    }
}

void SmartRise::displayMsg(const std::string &msg,const std::string& info,const std::string& detail)
{
    display.clear();

    display.draw_text(0, 0, "SmartRise");
    display.draw_text(0, 2, msg);
    display.draw_text(0, 4, info);
    display.draw_text(0, 6, detail);

    if (!display.show())
    {
        printf("OLED update failed\n");
    }
}