#pragma once
#include "Arduino.h"
class Stream:public Print{public:int available(){return 0;}int read(){return -1;}size_t readBytes(uint8_t*,size_t){return 0;}size_t readBytes(char*,size_t){return 0;}size_t write(uint8_t) override{return 1;}using Print::write;};
