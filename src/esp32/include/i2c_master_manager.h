#pragma once

#include <stdint.h>

void initI2CMaster();
bool sendI2CCommand(uint8_t cmd, uint8_t data);
