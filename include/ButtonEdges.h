#pragma once
#include <stdint.h>
// One button read from recorded edges. The main loop can stand still for a second or two (an nRF52 checks the
// signature of a received advert, a write to flash); a polled button lost presses then, and two quick ones
// looked like a hold that opened a menu. A timer records when the contact changed (Button.h), the loop reads it later.
class ButtonEdges {
 public:
  static constexpr uint32_t Bounce=15,Click=30,Hold=800,VeryLong=5000;
  // The level seen now, from the timer or the loop.
  void edge(bool pressed,uint32_t now){
    if(pressed==last)return;
    if(count&&now-at[(first+count-1)%Size]<Bounce){count--;last=pressed;return;} // a pulse this short is contact bounce
    if(count==Size)return; // full: the level is compared again when there is room
    at[(first+count++)%Size]=now;last=pressed;
  }
  // The next key: 13 a click, 0xa3 a hold, 0xa4 still held at 5 s (after 0xa3), 0 nothing.
  int next(uint32_t now){
    while(count&&now-at[first]>=Bounce){
      uint32_t t=at[first];first=(first+1)%Size;count--;held=!held;
      if(held){down=t;longSent=veryLongSent=false;continue;}
      if(!longSent&&t-down>=Hold)return 0xa3;
      if(!longSent&&t-down>Click)return 13;
      if(longSent&&!veryLongSent&&t-down>=VeryLong)return 0xa4;
    }
    if(!held||count)return 0;
    if(!longSent&&now-down>=Hold){longSent=true;return 0xa3;}
    if(longSent&&!veryLongSent&&now-down>=VeryLong){veryLongSent=true;return 0xa4;}
    return 0;
  }
 private:
  static constexpr uint8_t Size=32;
  uint32_t at[Size]={},down=0;uint8_t first=0,count=0;
  bool last=false,held=false,longSent=false,veryLongSent=false; // last: the recorded level, held: the level read so far
};
