#pragma once

class Beacon
{
private:
    bool initialized=false;
    bool bluetoothReady=false;

public:
    Beacon();
    
    void startAdvertising();
    void stopAdvertising();
};