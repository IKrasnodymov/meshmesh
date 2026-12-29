#pragma once
// A model of the SX1262 behind the RadioLib calls of src/MeshRadio.cpp, in virtual time (tools/mesh_sim/node.cpp).
// As in the chip, a flag is latched only when startReceive asked for it, stays until it is cleared or the receiver is
// restarted, and transmitting or restarting in the middle of a packet loses that packet.
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <vector>
#include "SPI.h"
uint32_t millis();
#define RADIOLIB_NC (0xFFFFFFFF)
#define RADIOLIB_ERR_NONE 0
#define RADIOLIB_ERR_TX_TIMEOUT (-5)
#define RADIOLIB_ERR_CRC_MISMATCH (-7)
#define RADIOLIB_LR11X0_LORA_SYNC_WORD_PRIVATE 0x12
#define RADIOLIB_SX126X_IRQ_TX_DONE 0x0001
#define RADIOLIB_SX126X_IRQ_RX_DONE 0x0002
#define RADIOLIB_SX126X_IRQ_PREAMBLE_DETECTED 0x0004
#define RADIOLIB_SX126X_IRQ_HEADER_VALID 0x0010
#define RADIOLIB_SX126X_IRQ_HEADER_ERR 0x0020
#define RADIOLIB_SX126X_IRQ_CRC_ERR 0x0040
#define RADIOLIB_SX126X_IRQ_TIMEOUT 0x0200
enum {RADIOLIB_IRQ_TX_DONE=0,RADIOLIB_IRQ_RX_DONE=1,RADIOLIB_IRQ_PREAMBLE_DETECTED=2,RADIOLIB_IRQ_HEADER_VALID=4,RADIOLIB_IRQ_HEADER_ERR=5,RADIOLIB_IRQ_CRC_ERR=6,RADIOLIB_IRQ_TIMEOUT=9};
#define RADIOLIB_IRQ_RX_DEFAULT_FLAGS ((1UL<<RADIOLIB_IRQ_RX_DONE)|(1UL<<RADIOLIB_IRQ_TIMEOUT)|(1UL<<RADIOLIB_IRQ_CRC_ERR)|(1UL<<RADIOLIB_IRQ_HEADER_VALID)|(1UL<<RADIOLIB_IRQ_HEADER_ERR))
class Module{public:static constexpr size_t RFSWITCH_MAX_PINS=5;enum {MODE_END_OF_TABLE,MODE_IDLE,MODE_RX,MODE_TX};struct RfSwitchMode_t{uint8_t mode;int values[RFSWITCH_MAX_PINS];};Module(int,int,int,int,SPIClass&){}};
#define END_OF_MODE_TABLE {Module::MODE_END_OF_TABLE,{}}
class SX1262 {
 public:
  explicit SX1262(Module*){}
  // What the ether (node.cpp) sees and does.
  struct Air {std::vector<uint8_t> data;uint32_t start=0,end=0;float snr=0;bool crcBad=false,noCrc=false;};
  std::vector<uint8_t> sending;uint32_t sendStart=0,sendEnd=0;bool sendNew=false;uint32_t cutOff=0,missed=0;
  void arrive(const Air& a){ // a packet begins to arrive
    if(mode!=Rx){missed++;return;}
    if(locked){incoming.crcBad=true;incoming.end=std::max(incoming.end,a.end);return;} // a collision spoils both
    locked=true;incoming=a;seen=0;
  }
  void noise(){if(mode==Rx)latch(RADIOLIB_SX126X_IRQ_PREAMBLE_DETECTED);} // a false preamble
  void tick(){
    uint32_t now=millis();
    if(mode==Tx&&int32_t(now-sendEnd)>=0){mode=Standby;irq|=RADIOLIB_SX126X_IRQ_TX_DONE;fire();}
    if(mode!=Rx||!locked)return;
    uint32_t at=now-incoming.start,symbol=symbolMs();
    if(seen<1&&at>=6*symbol){seen=1;latch(RADIOLIB_SX126X_IRQ_PREAMBLE_DETECTED);}
    if(seen<2&&at>=uint32_t(preambleSymbols+12)*symbol){seen=2;latch(RADIOLIB_SX126X_IRQ_HEADER_VALID);}
    if(int32_t(now-incoming.end)>=0){locked=false;buffer=incoming.data;snr=incoming.snr;noCrc=incoming.noCrc;
      if(incoming.crcBad)latch(RADIOLIB_SX126X_IRQ_CRC_ERR);latch(RADIOLIB_SX126X_IRQ_RX_DONE);}
  }
  // RadioLib
  int16_t begin(float f,float bw,uint8_t s,uint8_t c,uint8_t,int8_t,uint16_t preamble,float){frequency=f;bandwidth=bw;sf=s;cr=c;preambleSymbols=preamble;standby();return 0;}
  int16_t standby(){lose();mode=Standby;return 0;}
  int16_t sleep(){return standby();}
  int16_t startReceive(uint32_t,uint32_t flags,uint32_t mask){lose();irq=0;enabled=flags;dio=mask;mode=Rx;return 0;}
  int16_t startTransmit(const uint8_t* b,size_t n){lose();irq=0;sending.assign(b,b+n);sendStart=millis();sendEnd=sendStart+uint32_t(getTimeOnAir(n)/1000);sendNew=true;mode=Tx;return 0;}
  int16_t finishTransmit(){return standby();}
  int16_t readData(uint8_t* b,size_t n){memcpy(b,buffer.data(),std::min(n,buffer.size()));bool bad=irq&RADIOLIB_SX126X_IRQ_CRC_ERR;irq=0;return bad?RADIOLIB_ERR_CRC_MISMATCH:0;}
  size_t getPacketLength(){return buffer.size();}
  int16_t getLoRaRxHeaderInfo(uint8_t*,bool* crc){if(crc)*crc=!noCrc;return 0;}
  uint32_t getIrqFlags(){return irq;}
  int16_t clearIrqFlags(uint32_t f){irq&=~f;return 0;}
  float getRSSI(){return -90;}float getSNR(){return snr;}
  uint32_t getTimeOnAir(size_t n){ // microseconds, explicit header and CRC
    float symbol=float(1u<<sf)*1000/bandwidth;bool slow=symbol>=16000;float bits=8.0f*n-4.0f*sf+28+16;
    return uint32_t((preambleSymbols+4.25f+8+std::max(0.0f,ceilf(bits/(4*(sf-(slow?2:0)))))*cr)*symbol);}
  void setPacketReceivedAction(void(*f)()){action=f;}
  int16_t setRxBoostedGainMode(bool){return 0;}int16_t setCurrentLimit(float){return 0;}void setRfSwitchPins(uint32_t,uint32_t){}void setRfSwitchTable(const uint32_t*,const Module::RfSwitchMode_t*){}
  float frequency=0,bandwidth=62.5f;uint8_t sf=8,cr=6;
 private:
  enum {Standby,Rx,Tx} mode=Standby;uint32_t irq=0,enabled=0,dio=0;uint16_t preambleSymbols=32;
  bool locked=false,noCrc=false;uint8_t seen=0;Air incoming;std::vector<uint8_t> buffer;float snr=0;void(*action)()=nullptr;
  uint32_t symbolMs() const{return std::max(1u,uint32_t(float(1u<<sf)/bandwidth));}
  void lose(){if(locked){locked=false;cutOff++;}}
  void fire(){if(action)action();}
  void latch(uint32_t f){uint32_t bit=1;while(!(f>>bit&1)&&bit<16)bit++;if(!(enabled>>bit&1))return;irq|=f;if(dio>>bit&1)fire();}
};
class LR1110:public SX1262{public:using SX1262::SX1262;};
