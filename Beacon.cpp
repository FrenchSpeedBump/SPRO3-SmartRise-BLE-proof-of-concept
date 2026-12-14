#include "Beacon.hpp"
#include <pico/cyw43_arch.h>    //CYW43 is the wireless chip of our picoW so its needed to access wireless functions
#include "pico/btstack_cyw43.h" //guidecode between btstack and our cyw43chip
#include "btstack.h"            //main bt stack header - core bt functionality
#include <cstdint>              //for uint8_t
#include <cstdio>
#include <cstring>
#include "storage/ConfigStorage.hpp"

Beacon::Beacon()
{
}

static btstack_packet_callback_registration_t hci_event_callback_registration; // btstack strucutre- stores which function should be called when bt events happen(packet_handler)
static bool bluetoothInitialized = false;
static bool bluetoothReady = false;

static void updateAdvertising()
{
    BeaconConfig config = ConfigStorage::load(); // load major/minor -> its in config
    printf("Loaded Major: %u\n", config.major);
    printf("Loaded Minor: %u\n", config.minor);

    bd_addr_t null_addr;     // storage for bt address
    memset(null_addr, 0, 6); // fill 6 bytes(bt address size) with 0

    gap_advertisements_set_params( // how often and how we advertise
        0x00A0,                    // minimum interval ~ 0.30ms
        0x0140,                    // maximum interval => very frequent
        0x03,                      // Advertising type - 0=Connectable undirected advertising 0x03=nonconectable
        0,                         // Address Type - 0 - Use public address.
        null_addr,                 // Target address - broadcast to everybody(no specific target)
        0x07,                      // Channel map(0b111) - use all 3 advertising channels
        0x00                       // Filter Policy - Accept everyone
    );

    char beaconName[27];

    int nameLength = snprintf(beaconName, sizeof(beaconName), "SmartRise_%u_%u", config.major, config.minor);

    if (nameLength < 0 || nameLength > 26)
    {
        printf("Beacon name length is problem\n");
        return;
    }

    uint8_t adv_data[31];

    // ble flags
    adv_data[0] = 0x02;
    adv_data[1] = BLUETOOTH_DATA_TYPE_FLAGS;
    adv_data[2] = 0x06;

    // name
    adv_data[3] = static_cast<uint8_t>(nameLength + 1);
    adv_data[4] = BLUETOOTH_DATA_TYPE_COMPLETE_LOCAL_NAME;

    memcpy(&adv_data[5], beaconName, nameLength);

    /*static ble
    //simple ble
    static const uint8_t adv_data2[] =//packet the phone sees
    {
        0x02, BLUETOOTH_DATA_TYPE_FLAGS, 0x06, // 2 bytes follow 1 byte type 1 byte value , Flags field, 0x06 ~ Generally discoverable and BLE only

        0x0E, BLUETOOTH_DATA_TYPE_COMPLETE_LOCAL_NAME, // device name 1 for type 9 for name
        'S', 'm', 'a', 'r', 't', 'R', 'i', 's', 'e','_','1','_','1'
    };
    */
    /*ibeacon
    //ibeacon
    static const uint8_t adv_data[] =
    {
        // Flags
        0x02,0x01,0x06,

        // Complete Local Name | !!!!!will make ble packet too large - will not be ibeacon
        //0x0A, 0x09,
        //'S','m','a','r','t','R','i','s','e',

        // Manufacturer Specific Data
        0x1A,0xFF,

        // Apple Company ID (0x004C)
        0x4C, 0x00,

        // iBeacon Type
        0x02,0x15,

        // UUID
        0x12,0x34,0x56,0x78,
        0x12,0x34,
        0x56,0x78,
        0x12,0x34,
        0x56,0x78,0x9A,0xBC,0xDE,0xF0,

        // Major
        0x00,0x01,

        // Minor
        0x00,0x01,

        // Measured Power
        0xC5
    };*/
    gap_advertisements_enable(0);
    printf("Setting advertising data: %d bytes\n", nameLength + 5);
    gap_advertisements_set_data(nameLength + 5, (uint8_t *)adv_data); // supplying advertisment data ~ this is what we advertise
    printf("Enabling BLE advertising\n");
    gap_advertisements_enable(1); // enable advertising
    printf("Advertising as %s\n", beaconName);
    printf("Advertising as %s\n", beaconName);
}

static void packet_handler(uint8_t packetType, uint16_t channel, uint8_t *packet, uint16_t size) // btstacks calls it wheneven bt events occue
// type of packet received, bt channel information, actual bt packet, packet size in bytes
{
    if (packetType != HCI_EVENT_PACKET) // ignore non events
        return;
    switch (hci_event_packet_get_type(packet)) // reads event types
    {
    case BTSTACK_EVENT_STATE:                                           // bt state changed
        if (btstack_event_state_get_state(packet) != HCI_STATE_WORKING) // check if bt is ready
        {
            return;
        }
        printf("Bluetooth ready :0\n");
        bluetoothReady = true;
        updateAdvertising();
        break;
    }
}

void Beacon::startAdvertising()
{
    if (!bluetoothInitialized)
    {
        bluetoothInitialized=true;
        l2cap_init(); // Logical Link Control and Adaptation Protocol - BT transport layer
        sm_init();    // security manager - for bonding,pairing and encryption - no pairing but bt stack expects it

        hci_event_callback_registration.callback = &packet_handler; // when bt events happen call packet_handler

        hci_add_event_handler(&hci_event_callback_registration); // registers callback with BTstack

        hci_power_control(HCI_POWER_ON); // literally turns on BT
    }
    else if(bluetoothReady)
    {
        updateAdvertising();
    }
}

void Beacon::stopAdvertising()
{
    gap_advertisements_enable(0);
    printf("Bluetooth advertising stopped\n");
}