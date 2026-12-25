#pragma once
#include <stdint.h>
#include <stddef.h>
// Is a packet arriving now? The transceiver latches "preamble detected" and "header valid" until the receiver is
// restarted, so noise taken for a preamble would look like a packet for ever. Each flag therefore has a deadline
// after it is first seen: a preamble must turn into a header, a header into a received packet (as in stock
// MeshCore 1.17.1). No hardware here: tools/radio_test runs it on the host.
class ChannelSense {
 public:
  uint32_t preambleMs=181,payloadMs=4000;
  // preamble: symbols sent; airtimeUs: a packet of the largest size with this profile.
  void setup(uint8_t sf,float bandwidthKhz,uint8_t cr,uint16_t preamble,uint32_t airtimeUs){
    float symbolUs=float(uint32_t(1)<<sf)*1000.0f/bandwidthKhz;
    float header=(preamble+8+(sf<=6?6.25f:4.25f))*symbolUs; // the preamble, the sync word and the header
    float payload=airtimeUs>header?airtimeUs-header:4000000.0f;
    if(cr>=5&&cr<8)payload=payload*8/cr; // the sender may use another coding rate
    preambleMs=uint32_t(header/1000)+1;payloadMs=uint32_t(payload/1000)+1;reset();
  }
  void reset(){waiting=headerSeen=false;}
  // clear: the latched flags are stale, the caller clears them in the transceiver.
  bool receiving(bool preamble,bool header,bool headerError,uint32_t now,bool& clear){
    clear=false;
    if(headerError||(!preamble&&!header)){reset();return false;}
    if(header&&!headerSeen){headerSeen=true;waiting=true;since=now;}
    else if(!header&&headerSeen){headerSeen=false;since=now;} // the receiver was restarted: a new preamble
    else if(!waiting){waiting=true;since=now;}
    if(now-since<=(header?payloadMs:preambleMs))return true;
    clear=true;reset();return false;
  }
 private:
  uint32_t since=0;bool waiting=false,headerSeen=false;
};
