#pragma once

#include "storage/BeaconConfig.hpp"
#include "lwip/tcp.h"
#include <cstdint>

class HttpServer{
public:
    bool start(uint16_t port = 80);
    void stop();
    bool getPendingConfig(BeaconConfig& config);

private:
    tcp_pcb* listener=nullptr;
    static err_t onAccept(void* arg, tcp_pcb* client, err_t err);
    static err_t onReceive(void* arg, tcp_pcb* client, pbuf* data ,err_t err);
    BeaconConfig pendingConfig{0, 0};
    bool configPending = false;
};