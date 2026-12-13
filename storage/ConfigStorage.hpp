#pragma once

#include "BeaconConfig.hpp"

class ConfigStorage
{
public:
    static BeaconConfig load();
    static bool save(const BeaconConfig& config);
};