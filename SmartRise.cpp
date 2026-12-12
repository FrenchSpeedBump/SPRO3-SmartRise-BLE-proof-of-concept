#include <stdio.h>
#include <SmartRise.hpp>
#include <wifi_config.h>
#include <pico/cyw43_arch.h> //CYW43 is the wireless chip of our picoW so its needed to access wireless functions

SmartRise::SmartRise()
{
    counter = 0;
}
void SmartRise::initialise()
{
    printf("SmartRise initialized\n");

    //init the chip thingy that does bluetotth and wifi
    if(cyw43_arch_init())// initialize the wireless chip 0 success 1 failiue if(1) failed
    {
        printf("CYW43 init failed\n");
        return;
    }

    cyw43_arch_enable_sta_mode();//this turns on wifi

    int result = cyw43_arch_wifi_connect_timeout_ms(
        WIFI_SSID,
        WIFI_PASSWORD,
        CYW43_AUTH_WPA2_AES_PSK,
        30000
    );
    if(result!=0)
    {
        printf("Wifi connection failed: %d\n",result);
    }
    else
    {
        printf("Wifi connected to %s\n",WIFI_SSID);
    }

    beacon.startAdvertising();//this turns on bt advertisement
    //scanner.initialise();
    //scanner.startScan();
}
void SmartRise::update()
{
    counter++;
    printf("Counter: %d\n",counter);
    //scanner.update();
}