// One node on the host: the real src/MeshRadio.cpp and lib/MeshCore over the transceiver model of shim/RadioLib.h.
// Time stands still between commands; tools/mesh_sim/check.py starts several nodes and carries their packets.
//   NAME SEED [relay]          arguments
//   step MS                    run for MS milliseconds; prints the events, then "."
//   air HEX START END SNR [bad|nocrc]   a packet that began to arrive at START and ends at END
//   noise                      a false preamble
//   sf N | hello | text TO TEXT... | resend ID | forget | status
// Events: "tx HEX START END", "msg {JSON}" for each change of the history.
#include <iostream>
#include <sstream>
#include <random>
#include <string>
#include <map>
#include <vector>
#include "App.h"
#include "Hardware.h"
#include "MeshRadio.h"
#include "MeshServer.h"
#include "Notifications.h"
#include "ChessNet.h"
#include "ChessSync.h"
#include "ChessTour.h"
#include "Duel.h"
#include "Dice.h"
#include "Wardrive.h"
#include "Companion.h"
#include "Power.h"
#include "Regions.h"
static uint32_t now_=1000;static std::mt19937 rng;
uint32_t millis(){return now_;}
static time_t simTime(time_t* out){time_t t=1798000000+now_/1000;if(out)*out=t;return t;}
#ifdef __GLIBC__
extern "C" time_t time(time_t* out) noexcept{return simTime(out);}
#else
extern "C" time_t time(time_t* out){return simTime(out);}
#endif
void esp_fill_random(void* b,size_t n){for(size_t i=0;i<n;i++)((uint8_t*)b)[i]=uint8_t(rng());}uint32_t esp_random(){return rng();}
HardwareSerialShim Serial;EspShim ESP;SPIClass SPI;TwoWire Wire,Wire1;
size_t Print::print(const String& s){return write((const uint8_t*)s.c_str(),s.length());}
Config config;Hardware hardware;MeshServer meshServer;
int heltecFemTx=46;
#include "stubs.inc"
static std::string hex(const std::vector<uint8_t>& b){static const char* d="0123456789abcdef";std::string s;for(uint8_t c:b){s+=d[c>>4];s+=d[c&15];}return s;}
static std::map<uint32_t,std::string> shown;
static void events(){
  auto& r=meshRadio.radio;if(r.sendNew){r.sendNew=false;std::cout<<"tx "<<hex(r.sending)<<" "<<r.sendStart<<" "<<r.sendEnd<<"\n";}
  for(unsigned i=0;i<meshRadio.historyCount;i++){auto& m=meshRadio.history[i];
    // This runs every millisecond: the JSON only for a record whose bytes differ from the last look.
    static std::vector<std::vector<char>> seen;if(seen.size()<=i)seen.resize(i+1);const char* raw=(const char*)&m;
    if(seen[i].size()==sizeof m&&!memcmp(seen[i].data(),raw,sizeof m))continue;seen[i].assign(raw,raw+sizeof m);StaticJsonDocument<1024> d;
    d["id"]=m.id;d["out"]=m.outgoing;d["from"]=meshRadio.idText(m.source);d["to"]=meshRadio.idText(m.destination);d["name"]=m.name;d["text"]=m.text;d["status"]=int(m.status);d["tries"]=m.tries;d["heard"]=m.heard;d["route"]=int(m.route);d["hops"]=m.hops;
    String s;serializeJson(d,s);auto& old=shown[m.id];if(old!=s.c_str()){old=s.c_str();std::cout<<"msg "<<now_<<" "<<old<<"\n";}}
}
int main(int argc,char** argv){
  if(argc<3)return 2;rng.seed(atoi(argv[2]));
  strlcpy(config.name,argv[1],sizeof config.name);config.relay=argc>3;config.gps=false;config.netAuto=false;config.bootCounter=1;hardware.fsOk=true;
  channels::hashtagSecret("#test",meshRadio.channelList[0].secret);
  meshRadio.begin();events();
  std::string line;std::cout<<"ready "<<meshRadio.idText(meshRadio.nodeId).c_str()<<" "<<(meshRadio.ready?1:0)<<std::endl;
  while(std::getline(std::cin,line)){std::istringstream in(line);std::string c;in>>c;
    if(c=="step"){unsigned ms;in>>ms;while(ms--){now_++;meshRadio.radio.tick();meshRadio.tick();notifications::tick();events();}}
    else if(c=="air"){SX1262::Air a;std::string h,flag;in>>h>>a.start>>a.end>>a.snr>>flag;for(size_t i=0;i+1<h.size();i+=2)a.data.push_back(uint8_t(strtoul(h.substr(i,2).c_str(),nullptr,16)));a.crcBad=flag=="bad";a.noCrc=flag=="nocrc";meshRadio.radio.arrive(a);}
    else if(c=="noise")meshRadio.radio.noise();
    else if(c=="sf"){int n;in>>n;config.sf=n;std::cout<<"ok "<<meshRadio.applyConfig()<<"\n";}
    else if(c=="hello")std::cout<<"ok "<<meshRadio.sendHello()<<"\n";
    else if(c=="text"){std::string to,text;in>>to;std::getline(in,text);text.erase(0,1);uint64_t id=to=="public"?meshRadio.channelList[0].id:strtoull(to.c_str(),nullptr,16);std::cout<<"ok "<<meshRadio.sendMessage(text.c_str(),id)<<" "<<meshRadio.event.c_str()<<"\n";}
    else if(c=="frame"){std::string h;in>>h;std::vector<uint8_t> f;for(size_t i=0;i+1<h.size();i+=2)f.push_back(uint8_t(strtoul(h.substr(i,2).c_str(),nullptr,16)));if(!f.empty())companion::command(f.data(),f.size(),companion::LinkUsb);uint8_t b[companion::MaxFrame];while(size_t n=companion::next(b,companion::LinkUsb))std::cout<<"frame "<<hex(std::vector<uint8_t>(b,b+n))<<"\n";}
    else if(c=="resend"){uint32_t id;in>>id;const ChatMessage* m=meshRadio.find(id,config.bootCounter);std::cout<<"ok "<<(m&&meshRadio.resend(*m))<<"\n";}
    else if(c=="status"){StaticJsonDocument<512> d;d["rx"]=meshRadio.rxCount;d["tx"]=meshRadio.txCount;d["rejected"]=meshRadio.rejected;d["relayed"]=meshRadio.relayed;d["peers"]=meshRadio.peerCount;d["waits"]=meshRadio.txWaits;d["stale"]=meshRadio.staleFlags;d["cut"]=meshRadio.radio.cutOff;d["missed"]=meshRadio.radio.missed;
      JsonObject paths=d.createNestedObject("paths");for(unsigned i=0;i<meshRadio.peerCount;i++)paths[String(meshRadio.peers[i].name)]=meshRadio.peers[i].pathLength;String s;serializeJson(d,s);std::cout<<s.c_str()<<"\n";}
    std::cout<<"."<<std::endl;
  }
}
