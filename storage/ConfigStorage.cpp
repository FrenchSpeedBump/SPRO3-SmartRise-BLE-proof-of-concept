#include "ConfigStorage.hpp"
#include "hardware/flash.h"
#include "hardware/sync.h"
#include "hardware/address_mapped.h"
#include <cstdint>
#include <cstring>

namespace
{
    constexpr uint32_t FLASH_OFFSET = PICO_FLASH_SIZE_BYTES - FLASH_SECTOR_SIZE;
    constexpr uint32_t MAGIC = 0x534D5254;

    struct StoredConfig
    {
        uint32_t magic;
        BeaconConfig config;
    };

    BeaconConfig ConfigStorage::load()
    {
        const auto *stored = reinterpret_cast<const StoredConfig *>(XIP_BASE + FLASH_OFFSET);
        if (stored->magic != MAGIC)
        {
            return {1, 1};
        }
        return stored->config;
    }

    bool ConfigStorage::save(const BeaconConfig &config)
    {
        uint8_t buffer[FLASH_PAGE_SIZE] = {0xFF};
        StoredConfig stored{MAGIC,config};

        memset(buffer, 0xFF, sizeof(buffer));
        memcpy(buffer, &stored, sizeof(stored));

        uint32_t interrupts = save_and_disable_interrupts();

        flash_range_erase(FLASH_OFFSET,FLASH_SECTOR_SIZE);
        flash_range_program(FLASH_OFFSET,buffer,FLASH_PAGE_SIZE);

        restore_interrupts(interrupts);
        return true;
    }
}