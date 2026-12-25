#pragma once
#include <stdint.h>
#include <stddef.h>
void esp_fill_random(void* buffer,size_t size);uint32_t esp_random();
