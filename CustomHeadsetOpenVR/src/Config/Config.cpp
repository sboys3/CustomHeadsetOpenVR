#include "Config.h"
Config driverConfig = {};
Config driverConfigOld = {};
Config defaultDriverConfig = {};
std::mutex driverConfigLock;
std::string driverVersion = "1.3.1";
std::atomic<uint32_t> driverConfigGeneration = {0};