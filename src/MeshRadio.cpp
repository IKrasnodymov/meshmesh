#if defined(MM_NRF52)
#pragma GCC optimize("Os") // 1 MB flash: chat, contacts and the companion frames are not speed-critical (the rest of the nRF52 image is -O2)
#endif
#include "MeshRadio.h"
#include "Notifications.h"
#include "ChannelPolicy.h"
#include "Config.h"
#include "Hardware.h"
#include <helpers/BaseChatMesh.h>
#include <helpers/StaticPoolPacketManager.h>
#include <helpers/SimpleMeshTables.h>
#include <helpers/TransportKeyStore.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <esp_system.h>
#include <bootloader_random.h>
#include <time.h>
#include <SHA256.h>
#include "ChessNet.h"
#include "Duel.h"
#include "ChessTour.h"
#include "ChessSync.h"
#include "Dice.h"
#include "MeshServer.h"
#include "Power.h"
#include "Companion.h"
#include "Remote.h"
#include "Regions.h"
#include "NetFind.h"
#include "Wardrive.h"
#include <CayenneLPP.h>
#include <helpers/SensorManager.h>
MeshRadio meshRadio;
// Companion app events (src/Companion.inc): frames for a connected MeshCore app.
namespace appLink {
void contactMessage(const ContactInfo& from,const mesh::Packet* packet,uint32_t stamp,const char* text);
void channelMessage(int index,const mesh::Packet* packet,uint32_t stamp,const char* text);
void channelData(int index,const mesh::Packet* packet,uint16_t type,const uint8_t* data,size_t size); // GRP_DATA for the app
void advert(const ContactInfo& c,bool added,uint8_t pathLen,const uint8_t* path);
void keyEvent(uint8_t code,const uint8_t* key); // path updated, contact deleted
void cliMessage(const ContactInfo& from,const mesh::Packet* packet,uint32_t stamp,const char* text);
void roomPost(const ContactInfo& room,const mesh::Packet* packet,uint32_t stamp,const uint8_t* author,const char* text);
void response(const ContactInfo& c,const uint8_t* data,uint8_t len); // a server's answer to a login or request
void traced(const mesh::Packet* packet,uint32_t tag,uint32_t auth,uint8_t flags,const uint8_t* snrs,const uint8_t* hashes,uint8_t pathLen);
void heard(float snr,float rssi,const uint8_t* raw,int len); // every received packet, as it came
}
// The screen's and web page's sessions with repeaters and rooms (src/Remote.inc): true when the answer was theirs.
namespace remote {
bool onResponse(const ContactInfo& c,const uint8_t* data,uint8_t len);
void onCli(const ContactInfo& c,const char* text);
bool onTrace(const mesh::Packet* packet,uint32_t tag,uint8_t flags,const uint8_t* snrs,const uint8_t* hashes,uint8_t pathLen);
}
// Region search (src/RegionSearch.inc): true when the packet answered it.
namespace regions {
bool onControl(const mesh::Packet* packet);
bool onResponse(const ContactInfo& c,const uint8_t* data,uint8_t len);
int peers(const uint8_t* hash,uint8_t* out,int max); // repeaters asked that are not contacts
const uint8_t* peerKey(uint8_t i);
bool onAnswer(const uint8_t* key,const uint8_t* data,uint8_t len);
}
// Network search (src/NetFind.inc): true when the packet answered its node discovery.
namespace netfind {bool onControl(const mesh::Packet* packet);}
namespace appLink {
bool discovered(const ContactInfo& c,const uint8_t* inPath,uint8_t inLen,const uint8_t* outPath,uint8_t outLen,uint8_t extraType,const uint8_t* extra,uint8_t extraLen); // true: an app's path discovery
uint32_t confirm(uint32_t ack,uint64_t& destination); // the message ID of an app's send; 0: not one
int scope(uint8_t key[16]); // the app's region for our floods: 0 - not set, 1 - none, 2 - key
void control(const mesh::Packet* packet); // a zero-hop control packet (node discovery answers) for the app
}
#if defined(MM_RADIO_SX1262)
constexpr uint32_t irqTxDone=RADIOLIB_SX126X_IRQ_TX_DONE,irqPreamble=RADIOLIB_SX126X_IRQ_PREAMBLE_DETECTED,irqHeader=RADIOLIB_SX126X_IRQ_HEADER_VALID,irqHeaderError=RADIOLIB_SX126X_IRQ_HEADER_ERR,irqRxDone=RADIOLIB_SX126X_IRQ_RX_DONE;
#elif defined(MM_RADIO_SX1276)
// SX127x has no preamble flag in LoRa mode; a valid header marks a packet being received.
constexpr uint32_t irqTxDone=RADIOLIB_SX127X_CLEAR_IRQ_FLAG_TX_DONE,irqPreamble=0,irqHeader=RADIOLIB_SX127X_CLEAR_IRQ_FLAG_VALID_HEADER,irqHeaderError=0,irqRxDone=RADIOLIB_SX127X_CLEAR_IRQ_FLAG_RX_DONE;
#else
constexpr uint32_t irqTxDone=RADIOLIB_LR11X0_IRQ_TX_DONE,irqPreamble=RADIOLIB_LR11X0_IRQ_PREAMBLE_DETECTED,irqHeader=RADIOLIB_LR11X0_IRQ_SYNC_WORD_HEADER_VALID,irqHeaderError=RADIOLIB_LR11X0_IRQ_HEADER_ERR,irqRxDone=RADIOLIB_LR11X0_IRQ_RX_DONE;
#endif
static volatile bool radioIrq=false;
static void IRAM_ATTR onRadioIrq(){radioIrq=true;powerRadioIrq();}
void radioIrqPending(){radioIrq=true;}
static uint64_t aliasOf(const uint8_t* key){uint64_t n=0;for(unsigned i=0;i<8;i++)n=(n<<8)|key[i];return n;}
static void copyUtf8(char* dest,const char* src,size_t cap){size_t n=strnlen(src,cap);if(n>=cap){n=cap-1;while(n&&(uint8_t(src[n])&0xc0)==0x80)n--;}memcpy(dest,src,n);dest[n]=0;}
class MeshCoreRadioAdapter:public mesh::Radio {
 MeshRadio& owner;
 public:
 explicit MeshCoreRadioAdapter(MeshRadio& o):owner(o){}
 int recvRaw(uint8_t* bytes,int cap) override {
  if(owner.transmitting||!radioIrq)return 0;radioIrq=false;
  int result=0;size_t n=owner.radio.getPacketLength();uint32_t flags=owner.radio.getIrqFlags();
#if !defined(MM_RADIO_SX1262) && !defined(MM_RADIO_SX1276)
  // LR1110: after a damaged header the next packets may come shifted in its buffer unless it goes through standby.
  if(flags&irqHeaderError)owner.radio.standby();
#endif
  if((flags&irqRxDone)&&n>=2&&n<=size_t(cap)){
   int rc=owner.radio.readData(bytes,n);
   // A header that promises no payload CRC: nothing checked these bytes, and MeshCore always sends with a CRC.
   bool crc=true;if(!rc&&!owner.radio.getLoRaRxHeaderInfo(nullptr,&crc)&&!crc)rc=RADIOLIB_ERR_CRC_MISMATCH;
   if(!rc){owner.lastRssi=owner.radio.getRSSI();owner.lastSnr=owner.radio.getSNR();owner.lastRxAt=millis();owner.rxCount++;result=n;}else owner.rejected++;
  }else owner.rejected++;
  owner.radioError=owner.startReceiving();owner.dirty=true;return result;
 }
 uint32_t getEstAirtimeFor(int len) override{return max(uint32_t(1),uint32_t(owner.radio.getTimeOnAir(len)/1000));}
 float packetScore(float snr,int) override{return constrain((snr+20.0f)/30.0f,0.0f,1.0f);}
 bool startSendRaw(const uint8_t* bytes,int len) override {
  radioIrq=false;owner.radioError=owner.radio.startTransmit(bytes,len);
  owner.transmitting=owner.radioError==0;if(owner.transmitting){memcpy(owner.lastFrame,bytes,len);owner.lastFrameSize=len;}else owner.startReceiving();return owner.transmitting;
 }
 bool isSendComplete() override{return owner.transmitting&&radioIrq&&(owner.radio.getIrqFlags()&irqTxDone);}
 void onSendFinished() override{owner.radioError=owner.radio.finishTransmit();owner.transmitting=false;radioIrq=false;owner.startReceiving();}
 bool isInRecvMode() const override{return owner.ready&&!owner.transmitting;}
 bool isReceiving() override{bool busy=owner.receivingNow();if(busy)owner.txWaits++;return busy;} // asked only when a packet waits to be sent
 void resetAGC() override{owner.recalibrate();} // the server's agc.reset.interval
 float getLastRSSI() const override{return owner.lastRssi;}
 float getLastSNR() const override{return owner.lastSnr;}
};
class CoreMillis:public mesh::MillisecondClock{public:unsigned long getMillis() override{return millis();}};
class CoreRandom:public mesh::RNG{public:void random(uint8_t* bytes,size_t n) override{esp_fill_random(bytes,n);}};
class CoreRtc:public mesh::RTCClock{uint32_t floor=1735689600U,baseMillis=0;public:uint32_t getCurrentTime() override{return max(uint32_t(max(time_t(0),time(nullptr))),uint32_t(floor+(millis()-baseMillis)/1000));}void setCurrentTime(uint32_t value) override{floor=max(floor,value);baseMillis=millis();}};
static CoreMillis coreMillis;static CoreRandom coreRandom;static CoreRtc coreRtc;
// Copies of a flood packet heard again are dropped here; those of a message in the history count as its repeats.
class CoreTables:public SimpleMeshTables{public:bool wasSeen(const mesh::Packet* p) override{
 bool seen=SimpleMeshTables::wasSeen(p);if(seen&&p->isRouteFlood()){uint8_t hash[MAX_HASH_SIZE];p->calculatePacketHash(hash);uint32_t id;memcpy(&id,hash,4);meshRadio.echo(id,p->path_len,p->path);}return seen;}};
static StaticPoolPacketManager corePool(24);static CoreTables coreTables;
// A path in MeshCore form (path_len: hash size and count) kept with a message, its first 24 bytes.
static void keepPath(ChatMessage& m,uint8_t len,const uint8_t* path){
 if(!path||!mesh::Packet::isValidPathLen(len))return;m.pathLen=len;memset(m.path,0,sizeof(m.path));
 memcpy(m.path,path,min(size_t(((len>>6)+1)*(len&63)),sizeof(m.path)));
}
static MeshCoreRadioAdapter coreRadio(meshRadio);
// One identity for every role. A stored key must match its private half; a new one avoids the reserved hashes.
static bool loadIdentity(Preferences& p,mesh::LocalIdentity& self,bool& created){
 uint8_t identity[96]={};created=false;bool valid;
 if(p.getBytesLength("identity")==96){p.getBytes("identity",identity,96);self.readFrom(identity,96);mesh::LocalIdentity derived;derived.readFrom(identity,64);valid=derived.matches(self)&&mesh::LocalIdentity::validatePrivateKey(identity);}
 else{bootloader_random_enable();do{self=mesh::LocalIdentity(&coreRandom);}while(self.pub_key[0]==0||self.pub_key[0]==255);bootloader_random_disable();self.writeTo(identity,96);valid=created=p.putBytes("identity",identity,96)==96;}
 memset(identity,0,sizeof(identity));return valid;
}
// Keep advert timestamps monotonic across resets even without an RTC.
static void restoreClockFloor(Preferences& p){uint32_t last=max(p.getUInt("last_advert",0),p.getUInt("last_tx",0));if(last<2147483647U)coreRtc.setCurrentTime(last+1);}
// Small files replaced whole: written to a temporary file first, then renamed over the old one; a reset
// between the two leaves the temporary file, which is read when the file itself is gone or damaged.
static const char* const ContactsFile="/meshmesh/contacts.bin";static const char* const ContactsTemp="/meshmesh/contacts.tmp";
bool readStored(const char* path,const char* temp,void* out,size_t size){
 if(!hardware.fsOk)return false;
 for(const char* name:{path,temp}){if(!LittleFS.exists(name))continue;File f=LittleFS.open(name,FILE_READ);if(!f)continue;bool ok=f.size()==size&&f.read((uint8_t*)out,size)==size;f.close();if(ok)return true;}
 return false;
}
bool writeStored(const char* path,const char* temp,const void* data,size_t size){
 if(!hardware.fsOk)return false;LittleFS.mkdir("/meshmesh");if(LittleFS.exists(temp))LittleFS.remove(temp);
 File f=LittleFS.open(temp,FILE_WRITE);if(!f)return false;bool ok=f.write((const uint8_t*)data,size)==size;f.close();
 if(!ok){LittleFS.remove(temp);return false;}
#if defined(MM_NRF52)
 if(LittleFS.exists(path)&&!LittleFS.remove(path))return false; // littlefs v1 of the Adafruit core does not rename over a file
#endif
 return LittleFS.rename(temp,path);
}
class MeshCoreBackend:public BaseChatMesh {
 friend struct CompanionCore;friend struct RemoteAccess;friend struct RegionAccess;
 MeshRadio& owner;
 uint32_t contactsDue=0;
 struct Forwarded {uint8_t hash[8]={};uint32_t at=0;} forwarded[32];unsigned nextForwarded=0;
 struct SavedContact {uint8_t key[32];char name[32];uint8_t type,pathLength,path[64];uint32_t advert;int32_t lat,lon;};
 struct ContactBlob {uint32_t version=1,count=0;SavedContact contacts[MAX_CONTACTS]={};uint8_t hash[32]={};};
 struct ReceivedId{uint64_t source=0;uint32_t stamp=0,hash=0;} received[128];unsigned nextReceived=0;
 bool duplicate(uint64_t source,uint32_t stamp,const char* text){uint32_t hash;mesh::Utils::sha256((uint8_t*)&hash,4,(const uint8_t*)text,strlen(text));for(const auto& r:received)if(r.source==source&&r.stamp==stamp&&r.hash==hash)return true;received[nextReceived]={source,stamp,hash};nextReceived=(nextReceived+1)%128;return false;}
 // True for a chat message kept in the history (not a copy, a chess command or a malformed text).
 bool receiveMessage(uint64_t source,uint64_t dest,uint32_t stamp,const char* name,const char* text,const mesh::Packet* packet,uint8_t hops){size_t n=strnlen(text,sizeof(ChatMessage::text));if(!n||n>=sizeof(ChatMessage::text)||!meshmesh::validUtf8((const uint8_t*)text,n)){owner.rejected++;return false;}if(duplicate(source,stamp,text))return false;for(unsigned i=0;i<owner.historyCount;i++){const auto& old=owner.history[i];if(old.protocol==2&&!old.outgoing&&old.source==source&&old.session==stamp&&!strcmp(old.text,text))return false;}
  // Chess commands come only from direct messages of keyed contacts, never from the channel.
  if(!channels::isChannel(dest)&&(chessNet.receive(source,name,text)||duels.receive(source,name,text)||tour::net.receive(source,name,text)||ledger::exchange.receive(source,name,text)||dicer.receive(source,name,text)))return false;
 ChatMessage m;m.source=source;m.destination=dest;m.timestamp=uint32_t(time(nullptr));m.session=stamp;m.route=packet->isRouteFlood()?ChatMessage::RouteFlood:ChatMessage::RouteDirect;m.hops=hops;
  // A flood packet carries the repeaters it passed; a direct one arrives with its path consumed.
  if(packet->isRouteFlood())keepPath(m,packet->path_len,packet->path);m.signal=true;m.snr=int8_t(constrain(lroundf(owner.lastSnr*4),-128,127));m.rssi=int16_t(lroundf(owner.lastRssi));m.heard=1;{uint8_t h[MAX_HASH_SIZE];packet->calculatePacketHash(h);memcpy(&m.packet,h,4);}
 mesh::Utils::sha256((uint8_t*)&m.id,4,(const uint8_t*)text,n);copyUtf8(m.name,name,sizeof(m.name));copyUtf8(m.text,text,sizeof(m.text));owner.addMessage(m);notifications::incoming(m);owner.event="New message from "+String(m.name);return true;}
 void updateContact(const ContactInfo& c,bool heard,uint8_t hops=255){ // hops 255: not known, kept
  if(!meshmesh::validUtf8((const uint8_t*)c.name,strnlen(c.name,sizeof(c.name)))){owner.rejected++;return;}
  uint64_t id=aliasOf(c.id.pub_key);Peer* p=owner.contact(id);if(!p){if(owner.peerCount>=MAX_CONTACTS)return;p=&owner.peers[owner.peerCount++];*p={};p->id=id;}
  // Short UI IDs are aliases only. Full keys are always used for cryptography.
  if(p->type&&memcmp(p->publicKey,c.id.pub_key,32)){owner.rejected++;owner.event="Contact ID collision";return;}
  memcpy(p->publicKey,c.id.pub_key,32);copyUtf8(p->name,c.name,sizeof(p->name));p->type=c.type;p->pathLength=c.out_path_len;p->position=c.gps_lat||c.gps_lon;p->latitude=c.gps_lat/1e6f;p->longitude=c.gps_lon/1e6f;
  if(heard){p->heard=true;p->seen=millis();p->rssi=owner.lastRssi;p->snr=owner.lastSnr;if(hops!=255)p->hops=hops;}owner.dirty=true;
 }
 // A full table makes room for a new node: MeshCore overwrites the contact heard longest ago that
 // is not a favourite. Favourites here are chat nodes and any node with chat history or a chess game.
 uint32_t protectedAt=0;
 bool keep(uint64_t id,uint8_t type){
  if(type==ADV_TYPE_CHAT)return true;
  for(unsigned i=0;i<owner.historyCount;i++){auto& m=owner.history[i];if(m.source==id||m.destination==id)return true;}
  for(auto& g:chessNet.matches)if(g.state!=ChessMatch::Free&&g.peer==id)return true;
  if(duels.playsWith(id))return true;
  return false;
 }
 void protectContacts(){for(int i=0;i<getNumContacts();i++){ContactInfo c;if(!getContactByIdx(i,c))continue;ContactInfo* p=lookupContactByPubKey(c.id.pub_key,32);if(p)p->flags=(p->flags&~1)|(keep(aliasOf(p->id.pub_key),p->type)?1:0);}protectedAt=millis();}
 protected:
 bool shouldOverwriteWhenFull() const override{return owner.autoAdd&1;}
 bool shouldAutoAddContactType(uint8_t type) const override{return type>=1&&type<=4&&(owner.autoAdd&(1u<<type));}
 uint8_t getAutoAddMaxHops() const override{return owner.autoAddHops;}
 void onContactOverwrite(const uint8_t* key) override{
  Peer* p=owner.contact(aliasOf(key));if(p){unsigned i=p-owner.peers;memmove(owner.peers+i,owner.peers+i+1,sizeof(Peer)*(owner.peerCount-i-1));owner.peerCount--;owner.peers[owner.peerCount]={};}
  owner.replaced++;contactsDue=millis()+2000;owner.dirty=true;appLink::keyEvent(0x8F,key);
 }
 public:
 // A contact known only by its key (no advert heard yet): messages to it go by flood until a path is found.
 // A backup (docs/backup.md) also gives the type and the position.
 bool learn(const uint8_t key[32],const char* name,uint8_t type=ADV_TYPE_CHAT,int32_t lat=0,int32_t lon=0){
  uint64_t id=aliasOf(key);if(!id||id==meshmesh::Broadcast||id==owner.nodeId)return false;
  if(auto* existing=owner.contact(id))return !memcmp(existing->publicKey,key,32);
  if(getNumContacts()>=MAX_CONTACTS)protectContacts();
  ContactInfo c={};c.id=mesh::Identity(key);copyUtf8(c.name,name,sizeof(c.name));c.type=type;c.out_path_len=OUT_PATH_UNKNOWN;c.lastmod=uint32_t(time(nullptr));c.gps_lat=lat;c.gps_lon=lon;
  if(!addContact(c))return false;updateContact(c,false);contactsDue=millis()+2000;return true;}
 protected:
 void onDiscoveredContact(ContactInfo& c,bool added,uint8_t pathLen,const uint8_t* path) override{
  // MeshCore also calls this for temporary adverts rejected by filters or a full table.
  if(added&&lookupContactByPubKey(c.id.pub_key,32)!=&c)return;
  updateContact(c,true,pathLen&63);contactsDue=millis()+2000;appLink::advert(c,added,pathLen,path);}
 ContactInfo* processAck(const uint8_t* data) override{
  uint32_t ack;memcpy(&ack,data,4);uint64_t appTo=0;uint32_t appId=appLink::confirm(ack,appTo);
  for(auto& wait:owner.pending)if(wait.active&&wait.started)for(unsigned i=0;i<wait.attempts;i++)if(wait.ack[i]==ack){
   Peer* p=owner.contact(wait.message.destination);ContactInfo* c=p?lookupContactByPubKey(p->publicKey,32):nullptr;if(!c)return nullptr;
   // The ACK packet itself is not at hand: its signal and hops may be a repeater's. Only a zero-hop direct
   // delivery proves the node still hears us directly.
   wait.active=false;updateContact(*c,false);if(wait.route[i]==ChatMessage::RouteDirect&&!wait.hops[i]){p->heard=true;p->seen=millis();p->hops=0;}
   owner.track(wait,i,true,c->out_path_len,c->out_path);owner.status(wait.message.id,ChatMessage::Delivered);if(!wait.message.game){owner.delivered++;owner.event="Delivered to "+String(c->name);hardware.beep();}return c;
  }
  // An app's message after its one attempt timed out: the app still counts it as delivered.
  if(appId){Peer* p=owner.contact(appTo);ContactInfo* c=p?lookupContactByPubKey(p->publicKey,32):nullptr;if(!c)return nullptr;owner.status(appId,ChatMessage::Delivered);owner.delivered++;owner.event="Delivered to "+String(c->name);return c;}
  return checkConnectionsAck(data); // a server's ACK of a keep-alive (logins of a companion app)
 }
 void onContactPathUpdated(const ContactInfo& c) override{updateContact(c,false);contactsDue=millis()+2000;appLink::keyEvent(0x81,c.id.pub_key);}
 // A flood packet carries the hops it travelled; a direct one arrives with its path consumed, so the
 // (symmetric) path to the sender stands for it.
 static uint8_t hopsOf(const ContactInfo& c,const mesh::Packet* packet){return packet->isRouteFlood()?packet->getPathHashCount():c.out_path_len==OUT_PATH_UNKNOWN?255:c.out_path_len&63;}
 void onMessageRecv(const ContactInfo& c,mesh::Packet* packet,uint32_t timestamp,const char* text) override{uint8_t hops=hopsOf(c,packet);updateContact(c,true,hops);if(receiveMessage(aliasOf(c.id.pub_key),owner.nodeId,timestamp,c.name,text,packet,hops))appLink::contactMessage(c,packet,timestamp,text);markConnectionActive(c);}
 // Replies of repeater and room CLIs and room posts: for a companion app (the screen does not show them yet).
 void onCommandDataRecv(const ContactInfo& c,mesh::Packet* packet,uint32_t stamp,const char* text) override{markConnectionActive(c);remote::onCli(c,text);appLink::cliMessage(c,packet,stamp,text);}
 // A room post: the room's conversation in the history, under its author's name (a contact, else its key).
 void onSignedMessageRecv(const ContactInfo& c,mesh::Packet* packet,uint32_t stamp,const uint8_t* author,const char* text) override{
  markConnectionActive(c);char name[25];ContactInfo* a=lookupContactByPubKey(author,4);
  if(a)copyUtf8(name,a->name,sizeof(name));else if(!memcmp(author,self_id.pub_key,4))copyUtf8(name,config.name,sizeof(name));else snprintf(name,sizeof(name),"%02X%02X%02X%02X",author[0],author[1],author[2],author[3]);
  receiveMessage(aliasOf(c.id.pub_key),owner.nodeId,stamp,name,text,packet,hopsOf(c,packet));appLink::roomPost(c,packet,stamp,author,text);
 }
 uint32_t calcFloodTimeoutMillisFor(uint32_t airtime) const override{return 15000+airtime*4+config.hops*5000;}
 // Our flood packets (messages, ACKs, path returns, requests, adverts) carry the path hash size chosen in the
 // settings and the transport code of their region (MeshRadio::scopeKey), if any.
 void floodKey(mesh::Packet* p,uint32_t delay,bool scoped,const uint8_t key[16]){
  if(!scoped){sendFlood(p,delay,config.pathHash);return;}
  TransportKey scope;memcpy(scope.key,key,16);uint16_t codes[2]={scope.calcTransportCode(p),0};sendFlood(p,codes,delay,config.pathHash);
 }
 void floodScoped(mesh::Packet* p,uint32_t delay,int channel=-1){uint8_t key[16];bool scoped=owner.scopeKey(channel,key);floodKey(p,delay,scoped,key);}
 int channelOf(const mesh::GroupChannel& ch) const{for(unsigned i=0;i<owner.channelCount;i++)if(!memcmp(owner.channelList[i].secret,ch.secret,16))return i;return -1;}
 void sendFloodScoped(const ContactInfo&,mesh::Packet* p,uint32_t delay) override{floodScoped(p,delay);}
 void sendFloodScoped(const mesh::GroupChannel& ch,mesh::Packet* p,uint32_t delay) override{floodScoped(p,delay,channelOf(ch));}
 uint32_t calcDirectTimeoutMillisFor(uint32_t airtime,uint8_t path) const override{return 10000+airtime*4*(1+(path&63));}
 void onSendTimeout() override{} // Facade owns four pending sends and bounded retries.
 void onChannelMessageRecv(const mesh::GroupChannel& channel,mesh::Packet* packet,uint32_t stamp,const char* text) override{
  uint64_t dest=::channels::idOf(channel.secret);const ::channels::Channel* c=owner.channel(dest);
  const char* split=strstr(text,": ");String name=split?String(text).substring(0,split-text):c?String(c->name):String("?");
  uint8_t hash[32];mesh::Utils::sha256(hash,32,(const uint8_t*)name.c_str(),name.length());uint64_t source=aliasOf(hash);
  // Channel sender names are unverified; never turn them into keyed contacts.
  if(receiveMessage(source,dest,stamp,name.c_str(),split?split+2:text,packet,packet->isRouteFlood()?packet->getPathHashCount():255))appLink::channelMessage(owner.channelIndex(dest),packet,stamp,text);
 }
 // MCMP v3 in the binary envelope of MCO Advanced (type 0x0120: length and name of the sender, 0x20, body): kept in the
 // history as the text form of the same message, "mcmp3:" and the body in basE91.
 void compressedMessage(const mesh::GroupChannel& channel,const mesh::Packet* packet,const uint8_t* data,size_t size){
  size_t name=size?data[0]:0;if(name>127||name+7>size||data[1+name]!=0x20||(data[2+name]&~7)||!meshmesh::validUtf8(data+1,name))return;
  const uint8_t* body=data+2+name;size-=2+name;uint32_t stamp;memcpy(&stamp,body+1,4);
  char sender[128],text[sizeof(ChatMessage::text)]="mcmp3:";memcpy(sender,data+1,name);sender[name]=0;size_t n=6;uint32_t bits=0;unsigned held=0;
  static const char digits[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!#$%&()*+,./:;<=>?@[]^_`{|}~\"";
  for(size_t i=0;i<size;i++){bits|=uint32_t(body[i])<<held;held+=8;if(held<=13)continue;
   unsigned width=(bits&8191)>88?13:14,v=bits&((1u<<width)-1);bits>>=width;held-=width;if(n+5>sizeof(text))return;text[n++]=digits[v%91];text[n++]=digits[v/91];}
  if(held){text[n++]=digits[bits%91];if(held>7||bits>90)text[n++]=digits[bits/91];}text[n]=0;
  uint8_t hash[8];mesh::Utils::sha256(hash,8,(const uint8_t*)sender,name);
  receiveMessage(aliasOf(hash),::channels::idOf(channel.secret),stamp,name?sender:"?",text,packet,packet->isRouteFlood()?packet->getPathHashCount():255);
 }
 void onChannelDataRecv(const mesh::GroupChannel& channel,mesh::Packet* packet,uint16_t type,const uint8_t* data,size_t size) override{
  if(type==0x0120)compressedMessage(channel,packet,data,size);appLink::channelData(channelOf(channel),packet,type,data,size);
 }
 void logRxRaw(float snr,float rssi,const uint8_t raw[],int len) override{appLink::heard(snr,rssi,raw,len);}
 uint8_t onContactRequest(const ContactInfo&,uint32_t,const uint8_t*,uint8_t,uint8_t*) override{return 0;}
 void onContactResponse(const ContactInfo& c,const uint8_t* data,uint8_t len) override{if(!regions::onResponse(c,data,len)&&!remote::onResponse(c,data,len))appLink::response(c,data,len);}
 void onControlDataRecv(mesh::Packet* p) override{if(!netfind::onControl(p)&&!regions::onControl(p))appLink::control(p);} // zero-hop node discovery
 // The region search asks repeaters that need not be contacts: their answers are matched after the contacts'.
 int contactMatches=0;uint8_t regionPeers[MAX_SEARCH_RESULTS];
 int searchPeersByHash(const uint8_t* hash) override{contactMatches=BaseChatMesh::searchPeersByHash(hash);return contactMatches+regions::peers(hash,regionPeers,MAX_SEARCH_RESULTS-contactMatches);}
 void getPeerSharedSecret(uint8_t* secret,int i) override{if(i<contactMatches){BaseChatMesh::getPeerSharedSecret(secret,i);return;}if(const uint8_t* k=regions::peerKey(regionPeers[i-contactMatches]))self_id.calcSharedSecret(secret,k);}
 void onPeerDataRecv(mesh::Packet* p,uint8_t type,int i,const uint8_t* secret,uint8_t* data,size_t len) override{
  if(i<contactMatches){BaseChatMesh::onPeerDataRecv(p,type,i,secret,data,len);return;}
  const uint8_t* k=regions::peerKey(regionPeers[i-contactMatches]);if(k&&type==PAYLOAD_TYPE_RESPONSE)regions::onAnswer(k,data,len);
 }
 bool onPeerPathRecv(mesh::Packet* p,int i,const uint8_t* secret,uint8_t* path,uint8_t pathLen,uint8_t extraType,uint8_t* extra,uint8_t extraLen) override{return i<contactMatches&&BaseChatMesh::onPeerPathRecv(p,i,secret,path,pathLen,extraType,extra,extraLen);}
 void onTraceRecv(mesh::Packet* packet,uint32_t tag,uint32_t auth,uint8_t flags,const uint8_t* snrs,const uint8_t* hashes,uint8_t pathLen) override{if(!remote::onTrace(packet,tag,flags,snrs,hashes,pathLen))appLink::traced(packet,tag,auth,flags,snrs,hashes,pathLen);}
 // The answer to an app's path discovery reports both paths and is not stored as the route (as in stock MeshCore).
 bool onContactPathRecv(ContactInfo& c,uint8_t* inPath,uint8_t inLen,uint8_t* outPath,uint8_t outLen,uint8_t extraType,uint8_t* extra,uint8_t extraLen) override{
  if(appLink::discovered(c,inPath,inLen,outPath,outLen,extraType,extra,extraLen))return false;
  return BaseChatMesh::onContactPathRecv(c,inPath,inLen,outPath,outLen,extraType,extra,extraLen);
 }
 // As the stock companion and repeater: any moment of 2.5 airtimes. The base class has five fixed moments, and with
 // short messages at SF8/62.5 kHz the second one (183 ms) fell on the ACK of the recipient (200 ms): neither heard
 // the other start, and the sender lost every third ACK beside a relay.
 uint32_t relayDelay(const mesh::Packet* p,float share){uint32_t t=_radio->getEstAirtimeFor(p->getPathByteLen()+p->payload_len+2)*share;return getRNG()->nextInt(0,5*t+1);}
 uint32_t getRetransmitDelay(const mesh::Packet* p) override{return relayDelay(p,.5f);}
 uint32_t getDirectRetransmitDelay(const mesh::Packet* p) override{return relayDelay(p,.2f);}
 // Our ACK goes between the first two moments of relays that still have them (MeshMesh before 0.35.0).
 uint32_t getFloodAckDelay(const mesh::Packet* p) const override{return constrain(_radio->getEstAirtimeFor(p->getPathByteLen()+p->payload_len+2)/4,uint32_t(60),uint32_t(200));}
 bool allowPacketForward(const mesh::Packet* p) override{bool allowed=config.relay&&config.hops>0&&!netfind::running()&&p->getPathHashCount()<config.hops;if(allowed){auto& f=forwarded[nextForwarded];p->calculatePacketHash(f.hash);f.at=millis();nextForwarded=(nextForwarded+1)%32;}return allowed;}
 int calcRxDelay(float,uint32_t) const override{return 0;}
 void logTx(mesh::Packet* packet,int) override{
  owner.txCount++;uint8_t hash[8];packet->calculatePacketHash(hash);uint32_t id;memcpy(&id,hash,4);
  bool own=false;for(auto& p:owner.pending)if(p.active&&p.started&&p.hash==id){if(p.probe)wardrive::probeSent(p.message.id,id);owner.status(p.message.id,ChatMessage::Sent);own=true;if(::channels::isChannel(p.message.destination)){p.active=false;p.again=config.channelRetry&&!p.probe&&!p.repeat&&owner.repeaterAt&&millis()-owner.repeaterAt<MeshRadio::RepeaterFresh?max(1UL,(unsigned long)(millis()+MeshRadio::EchoWait)):0;if(p.repeat)notifications::waitAgain(id);}}
  if(!own)for(auto& f:forwarded)if(f.at&&millis()-f.at<60000&&!memcmp(f.hash,hash,8)){owner.relayed++;f.at=0;break;}owner.dirty=true;
 }
 void logTxFail(mesh::Packet* packet,int) override{uint8_t hash[8];packet->calculatePacketHash(hash);uint32_t id;memcpy(&id,hash,4);for(auto& p:owner.pending)if(p.active&&p.hash==id)owner.failed(p,true);owner.radioError=owner.radioError?owner.radioError:RADIOLIB_ERR_TX_TIMEOUT;owner.event="Radio TX error "+String(owner.radioError);owner.dirty=true;}
 // Only the joined channels match (the free table slots would match their own hash byte).
 int searchChannelsByHash(const uint8_t* hash,mesh::GroupChannel dest[],int max) override{
  int n=0;for(unsigned i=0;i<owner.channelCount&&n<max;i++){ChannelDetails d;if(getChannel(i,d)&&d.channel.hash[0]==hash[0])dest[n++]=d.channel;}return n;
 }
 mesh::DispatcherAction onRecvPacket(mesh::Packet* pkt) override{
  uint8_t type=pkt->getPayloadType();if(pkt->isRouteFlood()&&pkt->getPathHashCount())owner.repeaterAt=max(1UL,(unsigned long)millis());
#if MM_WARDRIVE
  if(wardrive::running()){uint8_t hash[MAX_HASH_SIZE];pkt->calculatePacketHash(hash);uint32_t id;memcpy(&id,hash,4);wardrive::heard(id,type,pkt->isRouteFlood(),pkt->path_len,pkt->path,pkt->payload,pkt->payload_len,owner.lastSnr,owner.lastRssi);}
#endif
  if((type==PAYLOAD_TYPE_GRP_TXT||type==PAYLOAD_TYPE_GRP_DATA)&&pkt->payload_len>3){mesh::GroupChannel found[1];if(!searchChannelsByHash(pkt->payload,found,1)){uint8_t hash[8];pkt->calculatePacketHash(hash);uint32_t id;memcpy(&id,hash,4);owner.noteChannel(pkt->payload,pkt->payload_len,id);}}
  return BaseChatMesh::onRecvPacket(pkt);
 }
 public:
 bool identitySaved=false,announce=false;
 void syncChannels(){for(unsigned i=0;i<::channels::Max;i++){ChannelDetails d={};if(i<owner.channelCount){memcpy(d.channel.secret,owner.channelList[i].secret,16);strlcpy(d.name,owner.channelList[i].name,sizeof(d.name));}setChannel(i,d);}}
 MeshCoreBackend(MeshRadio& o):BaseChatMesh(coreRadio,coreMillis,coreRandom,coreRtc,corePool,coreTables),owner(o){}
 bool initialize(){
  Preferences p;if(!p.begin("meshmesh-mc",false))return false;bool created;
  if(!loadIdentity(p,self_id,created)){p.end();return false;}announce=created;identitySaved=true;
  owner.nodeId=aliasOf(self_id.pub_key);syncChannels();ChannelDetails channel;getChannel(0,channel);mesh::Utils::sha256((uint8_t*)&owner.networkId,4,channel.channel.secret,16);
  // Like a stock companion, the node announces itself on its own only when a new key, a new name or a return
  // from the repeater role has not been announced yet; otherwise adverts are manual (ADV, position, "hello").
  if(p.getString("adv_name","")!=config.name||p.getUChar("adv_type",ADV_TYPE_CHAT)!=ADV_TYPE_CHAT)announce=true;
  restoreClockFloor(p);
  uint16_t policy=p.getUShort("autoadd",31);owner.autoAdd=policy&31;owner.autoAddHops=policy>>8;
  // Contacts live in MeshMesh storage; an older firmware kept them in NVS, which is moved once and freed.
  {ContactBlob* blob=new ContactBlob;bool found=readStored(ContactsFile,ContactsTemp,blob,sizeof(*blob))&&validBlob(*blob),fromNvs=false;
   // Previous images stored exactly 24 slots. The checksum follows the last slot.
   constexpr size_t legacySize=sizeof(ContactBlob)-(MAX_CONTACTS-24)*sizeof(SavedContact);
   size_t storedSize=sizeof(ContactBlob);
   if(!found&&legacySize!=storedSize&&readStored(ContactsFile,ContactsTemp,blob,legacySize)&&validBlob(*blob,24)){
    found=true;storedSize=legacySize;
   }
   if(!found){
    storedSize=p.getBytesLength("contacts");
    if((storedSize==legacySize||storedSize==sizeof(ContactBlob))&&p.getBytes("contacts",blob,storedSize)==storedSize)
     found=fromNvs=validBlob(*blob,storedSize==legacySize?24:MAX_CONTACTS);
   }
   if(found&&hardware.fsOk&&p.isKey("contacts")&&(!fromNvs||writeStored(ContactsFile,ContactsTemp,blob,storedSize)))p.remove("contacts");
   if(found)for(unsigned i=0;i<blob->count;i++){auto& saved=blob->contacts[i];if(!mesh::Packet::isValidPathLen(saved.pathLength)&&saved.pathLength!=OUT_PATH_UNKNOWN)continue;ContactInfo c={};c.id=mesh::Identity(saved.key);memcpy(c.name,saved.name,32);c.name[31]=0;if(!meshmesh::validUtf8((const uint8_t*)c.name,strlen(c.name)))continue;c.type=saved.type;c.out_path_len=saved.pathLength;memcpy(c.out_path,saved.path,64);c.last_advert_timestamp=saved.advert;c.lastmod=min(saved.advert,coreRtc.getCurrentTime());c.gps_lat=saved.lat;c.gps_lon=saved.lon;addContact(c);updateContact(c,false);} // last advert: the order of replacement
   delete blob;
  }p.end();begin();return true;
 }
 void saveContacts(){ContactBlob* blob=new ContactBlob;blob->count=min(getNumContacts(),MAX_CONTACTS);for(unsigned i=0;i<blob->count;i++){ContactInfo c;if(!getContactByIdx(i,c))continue;auto& dest=blob->contacts[i];memcpy(dest.key,c.id.pub_key,32);memcpy(dest.name,c.name,32);dest.type=c.type;dest.pathLength=c.out_path_len;memcpy(dest.path,c.out_path,64);dest.advert=c.last_advert_timestamp;dest.lat=c.gps_lat;dest.lon=c.gps_lon;}mesh::Utils::sha256(blob->hash,32,(const uint8_t*)blob,offsetof(ContactBlob,hash));
  // Without MeshMesh storage (another firmware's LittleFS) the contacts stay in NVS as before.
  bool saved=writeStored(ContactsFile,ContactsTemp,blob,sizeof(*blob));if(!saved&&!hardware.fsOk){Preferences p;saved=p.begin("meshmesh-mc",false)&&p.putBytes("contacts",blob,sizeof(*blob))==sizeof(*blob);p.end();}
  owner.contactsSaved=saved;delete blob;contactsDue=0;}
 static bool validBlob(const ContactBlob& b,unsigned slots=MAX_CONTACTS){
  const uint8_t* data=reinterpret_cast<const uint8_t*>(&b);
  size_t size=offsetof(ContactBlob,contacts)+slots*sizeof(SavedContact);
  uint8_t digest[32];mesh::Utils::sha256(digest,32,data,size);
  return b.version==1&&b.count<=slots&&!memcmp(digest,data+size,32);
 }
 // The stamp is stored before it goes on air: after a restart ours must be newer. A write takes the nRF52 almost a second,
 // so there a minute is reserved ahead and the messages of a conversation do not wait for the flash.
 uint32_t reservedTo=0;
#if defined(MM_NRF52)
 static constexpr uint32_t StampAhead=60;
#else
 static constexpr uint32_t StampAhead=0;
#endif
 bool reserveStamp(uint32_t stamp){
  if(stamp<=reservedTo)return true;
  Preferences p;if(!p.begin("meshmesh-mc",false))return false;bool saved=p.putUInt("last_tx",stamp+StampAhead)==4;p.end();if(saved)reservedTo=stamp+StampAhead;return saved;}
 bool advertise(bool requirePosition=false,bool zeroHop=false){if(!identitySaved||!config.bootCounter)return false;if(requirePosition&&!hardware.gpsFix())return false;coreRtc.setCurrentTime(coreRtc.getCurrentTimeUnique());auto* pkt=config.gps&&hardware.gpsFix()?createSelfAdvert(config.name,hardware.gps.location.lat(),hardware.gps.location.lng()):createSelfAdvert(config.name);if(!pkt)return false;uint32_t stamp=meshmesh::get32(pkt->payload+32);Preferences p;if(!p.begin("meshmesh-mc",false)){releasePacket(pkt);return false;}bool saved=p.putUInt("last_advert",stamp)==4;if(saved){p.putString("adv_name",config.name);p.putUChar("adv_type",ADV_TYPE_CHAT);}p.end();if(!saved){releasePacket(pkt);return false;}if(zeroHop)sendZeroHop(pkt);else floodScoped(pkt,0);return true;}
 // A relayed path came with a path return and is used as is (the retries flood). "Direct" holds only while the
 // node is heard without relays: within 30 minutes and 5 dB over the SF floor (nodes do not announce periodically).
 bool pathTrusted(const ContactInfo& c){
  if(c.out_path_len&63)return true;Peer* p=owner.contact(aliasOf(c.id.pub_key));
  return p&&p->heard&&p->hops==0&&millis()-p->seen<1800000&&p->snr>=-2.5f*(config.sf-4)+5;
 }
 bool startMessage(MeshRadio::Pending& wait){
  mesh::Packet* packet=nullptr;unsigned attempt=wait.attempts;
  if(::channels::isChannel(wait.message.destination)){int i=owner.channelIndex(wait.message.destination);ChannelDetails channel;if(i<0||!getChannel(i,channel))return false;uint8_t bytes[5+MAX_TEXT_LEN]={};meshmesh::put32(bytes,wait.wireTimestamp);String text=String(config.name)+": "+wait.message.text;memcpy(bytes+5,text.c_str(),text.length());packet=createGroupDatagram(PAYLOAD_TYPE_GRP_TXT,channel.channel,bytes,5+text.length());}
  else{Peer* p=owner.contact(wait.message.destination);if(!p)return false;ContactInfo* c=lookupContactByPubKey(p->publicKey,32);if(!c||(c->type!=ADV_TYPE_CHAT&&c->type!=ADV_TYPE_ROOM&&!wait.app)){owner.event="Contact is not a chat node";return false;} // posts go to rooms too
   // Stock MeshCore layout. Keep timestamp/text stable for retries; attempt changes the ACK/hash.
   uint8_t wire=wait.app?wait.appAttempt:attempt,bytes[5+MAX_TEXT_LEN]={};meshmesh::put32(bytes,wait.wireTimestamp);bytes[4]=wire&3;size_t n=strlen(wait.message.text);memcpy(bytes+5,wait.message.text,n);mesh::Utils::sha256((uint8_t*)&wait.ack[attempt],4,bytes,5+n,self_id.pub_key,32);packet=createDatagram(PAYLOAD_TYPE_TXT_MSG,c->id,c->getSharedSecret(self_id),bytes,5+n);
   // Only the first attempt follows a trusted path; the retries flood, so a broken route does not lose the
   // message and the receiver's flood reply carries the new path back.
   if(packet){uint8_t hash[8];packet->calculatePacketHash(hash);memcpy(&wait.hash,hash,4);uint32_t airtime=coreRadio.getEstAirtimeFor(packet->getRawLength());
    bool viaPath=!wire&&c->out_path_len!=OUT_PATH_UNKNOWN&&pathTrusted(*c);wait.route[attempt]=viaPath?ChatMessage::RouteDirect:ChatMessage::RouteFlood;wait.hops[attempt]=viaPath?c->out_path_len&63:255;
    if(viaPath){sendDirect(packet,c->out_path,c->out_path_len);wait.due=millis()+calcDirectTimeoutMillisFor(airtime,c->out_path_len);}else{floodKey(packet,0,wait.scoped,wait.scopeKey);wait.due=millis()+calcFloodTimeoutMillisFor(airtime);}}
  }
  if(!packet)return false;
  if(::channels::isChannel(wait.message.destination)){uint8_t hash[8];packet->calculatePacketHash(hash);memcpy(&wait.hash,hash,4);wait.route[attempt]=ChatMessage::RouteFlood;wait.hops[attempt]=255;floodKey(packet,0,wait.scoped,wait.scopeKey);wait.due=millis()+45000;}
  {Peer* p=::channels::isChannel(wait.message.destination)?nullptr:owner.contact(wait.message.destination);ContactInfo* c=p&&wait.route[attempt]==ChatMessage::RouteDirect?lookupContactByPubKey(p->publicKey,32):nullptr;
   owner.track(wait,attempt,false,c?c->out_path_len:255,c?c->out_path:nullptr);}wait.started=true;wait.attempts++;return true;
 }
 // Path reset and removal are stock MeshCore contact operations; the next advert re-adds a removed node.
 bool resetPath(const uint8_t* key){ContactInfo* c=lookupContactByPubKey(key,32);if(!c)return false;resetPathTo(*c);saveContacts();return true;}
 bool forget(const uint8_t* key){ContactInfo* c=lookupContactByPubKey(key,32);if(!c||!removeContact(*c))return false;saveContacts();return true;}
 void flush(){if(contactsDue)saveContacts();}
 void tick(){if(!protectedAt||millis()-protectedAt>=5000)protectContacts();loop();int32_t late=contactsDue?int32_t(millis()-contactsDue):-1;if(late>=0&&(late>15000||!owner.awaiting()))saveContacts();}
};
#if defined(MM_RADIO_SX1276)
// SX127x routes interrupts to fixed DIO pins: only RX done (DIO0) is used, CRC is checked by readData.
int16_t MeshRadio::startReceiving(){sense.reset();return radio.startReceive();}
#else
// The preamble flag is not among RadioLib's default ones: without it the SX126x never reports a packet that is
// arriving, and our transmission would cut it off (before 0.34.1).
int16_t MeshRadio::startReceiving(){sense.reset();constexpr uint32_t mask=(1UL<<RADIOLIB_IRQ_RX_DONE)|(1UL<<RADIOLIB_IRQ_CRC_ERR)|(1UL<<RADIOLIB_IRQ_HEADER_ERR)|(1UL<<RADIOLIB_IRQ_TIMEOUT);return radio.startReceive(UINT32_MAX,RADIOLIB_IRQ_RX_DEFAULT_FLAGS|(1UL<<RADIOLIB_IRQ_PREAMBLE_DETECTED),mask);}
#endif
bool MeshRadio::receivingNow(){
 if(!ready||transmitting)return false;if(radioIrq)return true; // read first: transmitting overwrites its buffer
 uint32_t flags=radio.getIrqFlags();if(flags&irqRxDone)return true;
 bool stale,busy=sense.receiving(flags&irqPreamble,flags&irqHeader,flags&irqHeaderError,millis(),stale);
 if(stale){staleFlags++;radio.clearIrqFlags(irqPreamble|irqHeader);}
 return busy;
}
String MeshRadio::idText(uint64_t id) const{if(id==meshmesh::Broadcast)return "ALL";char b[17];snprintf(b,sizeof(b),"%04lX%08lX",(unsigned long)(id>>32),(unsigned long)(id&0xffffffffu));return b;}
static const mesh::LocalIdentity* selfIdentity(MeshCoreBackend* core){return core?&core->self_id:meshServer.identity();}
const uint8_t* MeshRadio::nodeKey() const{auto* self=selfIdentity(core);return self?self->pub_key:nullptr;}
bool MeshRadio::nodeSign(uint8_t sig[64],const uint8_t* data,size_t size) const{auto* self=selfIdentity(core);if(!self)return false;self->sign(sig,data,size);return true;}
bool MeshRadio::nodeVerify(const uint8_t key[32],const uint8_t sig[64],const uint8_t* data,size_t size){mesh::Identity id(key);return id.verify(sig,data,size);}
bool MeshRadio::setAutoAdd(uint8_t mask,uint8_t hops){
 if(!core||mask>31||hops>64)return false;
 Preferences p;if(!p.begin("meshmesh-mc",false))return false;
 bool saved=p.putUShort("autoadd",mask|(uint16_t(hops)<<8))==2;p.end();
 if(saved){autoAdd=mask;autoAddHops=hops;}
 return saved;
}
bool MeshRadio::learnContact(const uint8_t key[32],const char* name,uint8_t type,int32_t lat,int32_t lon){return core&&type>=ADV_TYPE_CHAT&&type<=ADV_TYPE_SENSOR&&core->learn(key,name,type,lat,lon);}
// Backup (docs/backup.md): the node key in MeshCore's export format (the 64-byte private key, hex). A restored key is
// stored for the next start: the running mesh keeps the old one. 1 saved, 0 the same key, -1 invalid, -2 storage.
String MeshRadio::privateKeyText() const{auto* self=selfIdentity(core);if(!self)return "";uint8_t b[96];const_cast<mesh::LocalIdentity*>(self)->writeTo(b,96);char out[129];mesh::Utils::toHex(out,b,64);memset(b,0,sizeof b);String s(out);memset(out,0,sizeof out);return s;}
int MeshRadio::restoreKey(const String& hex){
 uint8_t b[96];bool hexOk=hex.length()==128;for(unsigned i=0;hexOk&&i<128;i++)hexOk=isxdigit((unsigned char)hex[i]);
 if(!hexOk||!mesh::Utils::fromHex(b,64,hex.c_str())||!mesh::LocalIdentity::validatePrivateKey(b)){memset(b,0,sizeof b);return -1;}
 mesh::LocalIdentity id;id.readFrom(b,64);id.writeTo(b,96);auto* self=selfIdentity(core);int r=0;
 if(!self||memcmp(self->pub_key,b+64,32)){Preferences p;r=p.begin("meshmesh-mc",false)&&p.putBytes("identity",b,96)==96?1:-2;if(r==1)p.remove("adv_name");p.end();} // a new key announces itself
 memset(b,0,sizeof b);return r;}
String MeshRadio::publicKeyText() const{auto* self=selfIdentity(core);if(!self)return "";char out[65];mesh::Utils::toHex(out,self->pub_key,32);return out;}
unsigned MeshRadio::messageLimit(uint64_t destination) const{return channels::isChannel(destination)?min(151U,unsigned(MAX_TEXT_LEN-strlen(config.name)-2)):151;}
bool MeshRadio::resetPath(uint64_t id){Peer* p=contact(id);if(!p||!core||!core->resetPath(p->publicKey))return false;p->pathLength=255;dirty=true;return true;}
bool MeshRadio::removeContact(uint64_t id){
 Peer* p=contact(id);if(!p||!core)return false;for(auto& wait:pending)if(wait.active&&wait.message.destination==id)return false;
 if(!core->forget(p->publicKey))return false;unsigned i=p-peers;memmove(peers+i,peers+i+1,sizeof(Peer)*(peerCount-i-1));peerCount--;peers[peerCount]={};dirty=true;return true;
}
Peer* MeshRadio::contact(uint64_t id){for(unsigned i=0;i<peerCount;i++)if(peers[i].id==id)return &peers[i];return nullptr;}
void MeshRadio::begin(){
 nodeId=ESP.getEfuseMac();loadChannels();
#if defined(MM_EMULATOR) // QEMU: no transceiver, the chat node still starts for protocol checks (tools/companion_check.py)
 applyConfig();
#else
 if(!applyConfig()){restoreHistory();return;}
#endif
 if(config.role!=RoleNormal){ // MeshCore repeater or room server: no chat contacts or messages, the same key
  Preferences p;mesh::LocalIdentity self;bool created,loaded=p.begin("meshmesh-mc",false)&&loadIdentity(p,self,created);if(loaded)restoreClockFloor(p);p.end();
  if(!loaded||!meshServer.begin(config.role,coreRadio,coreMillis,coreRandom,coreRtc,corePool,coreTables,self)){ready=false;event="MeshCore identity storage error";}else{nodeId=aliasOf(self.pub_key);event=meshServer.room()?"MeshCore room server ready":"MeshCore repeater ready";}
 } else {core=new MeshCoreBackend(*this);if(!core->initialize()){ready=false;event="MeshCore identity storage error";}}
 restoreHistory();if(ready&&core&&core->announce)autoHelloDue=millis()+3000+esp_random()%2000;
}
bool MeshRadio::busy() const{return transmitting||corePool.getOutboundTotal()>0;}
void MeshRadio::flush(){if(core)core->flush();meshServer.flush();saveTick(true);}
void MeshRadio::sleep(){if(ready)radio.sleep();ready=false;}
void MeshRadio::cancelPending(){for(auto& p:pending){if(p.active)failed(p);p.again=0;}while(corePool.getOutboundTotal()){auto* packet=corePool.removeOutboundByIdx(0);corePool.free(packet);}}
namespace {uint32_t recalAt=0;bool recalFailed=false;}
bool radioRxBoostAdjustable(){
#if defined(MM_RADIO_SX1276) || defined(MM_BOARD_STATION_G2)
 return false;
#else
 return true;
#endif
}
bool radioLnaAdjustable(){
#if defined(MM_HELTEC_V4)
 extern int heltecFemTx;return heltecFemTx==5; // KCT8103L (V4.3, R8); the GC1109 of V4.2 keeps its LNA on in receive
#elif defined(MM_BOARD_T096)
 return true;
#else
 return false;
#endif
}
#if defined(MM_HELTEC_V4) || defined(MM_BOARD_T096)
// CTX of the front end: HIGH while transmitting. Receiving with CTX LOW goes through the LNA; with the KCT8103L,
// CTX HIGH in receive bypasses it (LoRaFEMControl of MeshCore), so the bypass keeps it HIGH in every mode.
static void frontEnd(int ctx){
 if(!radioLnaAdjustable()||config.lna){meshRadio.radio.setRfSwitchPins(RADIOLIB_NC,ctx);return;}
 static const Module::RfSwitchMode_t bypass[]={{Module::MODE_IDLE,{LOW,HIGH}},{Module::MODE_RX,{LOW,HIGH}},{Module::MODE_TX,{LOW,HIGH}},END_OF_MODE_TABLE};
 const uint32_t switchPins[Module::RFSWITCH_MAX_PINS]={RADIOLIB_NC,uint32_t(ctx),RADIOLIB_NC,RADIOLIB_NC,RADIOLIB_NC};meshRadio.radio.setRfSwitchTable(switchPins,bypass);
}
#endif
bool MeshRadio::applyConfig(){
 if(transmitting)return false;netfind::cancel();tuned=RadioProfile();cancelPending();return startRadio(false);
}
bool MeshRadio::tune(const RadioProfile& profile){if(transmitting)return false;tuned=profile;return startRadio(true);}
bool MeshRadio::recalibrate(){
 if(transmitting||receivingNow())return false; // not in the middle of a packet
 recalAt=millis();recalibrations++;recalFailed=!startRadio(true);return !recalFailed;
}
bool MeshRadio::startRadio(bool quiet){
 const RadioProfile r=tuned.set()?tuned:config.radio();uint16_t preamble=r.sf<=8?32:16;
#if defined(MM_RADIO_SX1276)
 radioError=radio.begin(r.frequency,r.bandwidth,r.sf,r.cr,RADIOLIB_SX127X_SYNC_WORD,config.power,preamble,0);
 if(radioError){delay(150);radioError=radio.begin(r.frequency,r.bandwidth,r.sf,r.cr,RADIOLIB_SX127X_SYNC_WORD,config.power,preamble,0);}ready=radioError==0;
#else
 radioError=radio.begin(r.frequency,r.bandwidth,r.sf,r.cr,RADIOLIB_LR11X0_LORA_SYNC_WORD_PRIVATE,config.power,preamble,pins::radioTcxo);
 if(radioError){delay(150);radioError=radio.begin(r.frequency,r.bandwidth,r.sf,r.cr,RADIOLIB_LR11X0_LORA_SYNC_WORD_PRIVATE,config.power,preamble,pins::radioTcxo);}ready=radioError==0;
#endif
 if(ready){
#if defined(MM_HELTEC_V4)
 // begin() leaves the SX1262's current protection at 60 mA; full power needs about 118 mA (MeshCore sets 140 too).
 radio.setCurrentLimit(140);extern int heltecFemTx;frontEnd(heltecFemTx);
#elif defined(MM_BOARD_T096)
 radio.setCurrentLimit(140);frontEnd(pins::femTx);
#elif defined(MM_RADIO_SX1276)
 radio.setCurrentLimit(120);radio.setCRC(true);
#elif defined(MM_RADIO_SX1262)
 radio.setCurrentLimit(140);if(pins::radioRxEn>=0)radio.setRfSwitchPins(pins::radioRxEn,RADIOLIB_NC);
#else
 static const uint32_t dios[Module::RFSWITCH_MAX_PINS]={RADIOLIB_LR11X0_DIO5,RADIOLIB_LR11X0_DIO6,RADIOLIB_NC,RADIOLIB_NC,RADIOLIB_NC};
 static const Module::RfSwitchMode_t modes[]={{LR11x0::MODE_STBY,{LOW,LOW}},{LR11x0::MODE_RX,{HIGH,LOW}},{LR11x0::MODE_TX,{HIGH,HIGH}},{LR11x0::MODE_TX_HP,{LOW,HIGH}},{LR11x0::MODE_TX_HF,{LOW,LOW}},{LR11x0::MODE_GNSS,{LOW,LOW}},{LR11x0::MODE_WIFI,{LOW,LOW}},END_OF_MODE_TABLE};radio.setRfSwitchTable(dios,modes);
#endif
 // Station G2: its LNA saturates with the boosted gain (MeshCore keeps it off on this board).
#if !defined(MM_RADIO_SX1276) && !defined(MM_BOARD_STATION_G2)
 radio.setRxBoostedGainMode(config.rxBoost);
#endif
 #if defined(MM_RX_PATCH) && !defined(MM_UI_PREVIEW)
 radio.patchReceiver();
#endif
 sense.setup(r.sf,r.bandwidth,r.cr,preamble,radio.getTimeOnAir(255));
 radio.setPacketReceivedAction(onRadioIrq);radioIrq=false;radioError=startReceiving();ready=radioError==0;
 }if(!quiet||!ready){event=ready?"MeshCore radio ready":"Radio error "+String(radioError);dirty=true;}return ready;
}
bool MeshRadio::sendHello(){return ready&&(core?core->advertise():meshServer.advertise());}
bool MeshRadio::sendPosition(){if(!config.gps||!hardware.gpsFix()){event="GPS: waiting for fix";dirty=true;return false;}return sendHello();}
bool MeshRadio::sendMessage(const String& text,uint64_t destination){return queue(text,destination,false);}
uint32_t MeshRadio::sendGame(const String& text,uint64_t destination){return channels::isChannel(destination)?0:queue(text,destination,true);}
uint32_t MeshRadio::sendProbe(const String& text,uint64_t channel){return channels::isChannel(channel)?queue(text,channel,true,true):0;}
// The app knows the repeats of its channel message by the time it gave (its frame 0x88 carries the packet), so it goes out unchanged.
bool MeshRadio::sendStamped(const String& text,uint64_t channel,uint32_t stamp){return channels::isChannel(channel)&&queue(text,channel,false,false,stamp);}
uint32_t MeshRadio::queue(const String& text,uint64_t destination,bool game,bool probe,uint32_t stamp){
 size_t n=text.length();if(!ready||!core||!config.bootCounter||!n||n>messageLimit(destination)||!meshmesh::validUtf8((const uint8_t*)text.c_str(),n)||!destination||destination==nodeId){event="Message: invalid or radio offline";dirty=true;return false;}
 if(channels::isChannel(destination)){if(channelIndex(destination)<0){event="Not a joined channel";dirty=true;return false;}}
 else{auto* p=contact(destination);if(!p||(p->type!=ADV_TYPE_CHAT&&p->type!=ADV_TYPE_ROOM)){event="Send advert and discover chat contact first";dirty=true;return false;}} // a room takes posts
 Pending* slot=freeSlot();if(!slot){event="Waiting for ACKs";dirty=true;return false;}
 auto& wait=*slot;wait={};wait.active=true;auto& m=wait.message;m.source=nodeId;m.destination=destination;m.session=config.bootCounter;m.id=++sequence;m.timestamp=time(nullptr);m.outgoing=true;m.status=ChatMessage::Queued;strcpy(m.name,config.name);strcpy(m.text,text.c_str());m.game=game;wait.probe=probe;wait.scoped=scopeKey(channels::isChannel(destination)?channelIndex(destination):-1,wait.scopeKey);wait.wireTimestamp=stamp?stamp:coreRtc.getCurrentTimeUnique();if(!stamp&&!core->reserveStamp(wait.wireTimestamp)){wait.active=false;event="MeshCore timestamp storage error";dirty=true;return 0;}m.wire=wait.wireTimestamp;if(game){dirty=true;return m.id;}addMessage(m);event=channels::isChannel(destination)?"Queued: broadcast":"Queued: waiting for delivery";return m.id;
}
// A slot for a new message: a free one, else one that only waits to repeat a channel message.
MeshRadio::Pending* MeshRadio::freeSlot(){Pending* waiting=nullptr;for(auto& p:pending)if(!p.active){if(!p.again)return &p;if(!waiting||int32_t(p.again-waiting->again)<0)waiting=&p;}return waiting;}
// The second sending of a channel message changes nothing when it does not come out: the first one was sent.
void MeshRadio::failed(Pending& p,bool txError){p.active=false;if(!p.repeat)status(p.message.id,ChatMessage::Failed,txError);}
const ChatMessage* MeshRadio::find(uint32_t id,uint32_t session) const{for(unsigned i=0;i<historyCount;i++)if(history[i].id==id&&history[i].session==session&&history[i].outgoing&&history[i].protocol==2)return &history[i];return nullptr;}
bool MeshRadio::canResend(const ChatMessage& m) const{
 if(!m.outgoing||m.protocol!=2||m.source!=nodeId||historyProtected(m))return false;
 if(m.status==ChatMessage::Failed)return !channels::isChannel(m.destination)||channelIndex(m.destination)>=0;
 // Sent to a channel, and no repeat heard for as long as one may take.
 return channels::isChannel(m.destination)&&channelIndex(m.destination)>=0&&!m.heard&&m.status==ChatMessage::Sent&&uint32_t(time(nullptr))-m.timestamp>=30;
}
bool MeshRadio::resend(const ChatMessage& message){
 if(!canResend(message))return false;
 if(message.session!=config.bootCounter||!message.wire)return sendMessage(message.text,message.destination);
 for(auto& p:pending)if(!p.active&&p.message.id==message.id)p.again=0;
 Pending* slot=ready&&core?freeSlot():nullptr;if(!slot){event="Waiting for ACKs";dirty=true;return false;}
 bool toChannel=channels::isChannel(message.destination);auto& wait=*slot;wait={};wait.message=message;
 wait.scoped=scopeKey(toChannel?channelIndex(message.destination):-1,wait.scopeKey);
 // A direct message needs a new packet: the nodes drop the one they have seen without an ACK.
 wait.wireTimestamp=toChannel?message.wire:coreRtc.getCurrentTimeUnique();
 if(!toChannel&&!core->reserveStamp(wait.wireTimestamp)){event="MeshCore timestamp storage error";dirty=true;return false;}
 wait.message.wire=wait.wireTimestamp;wait.active=true;
 for(unsigned i=0;i<historyCount;i++)if(history[i].outgoing&&history[i].session==message.session&&history[i].id==message.id)history[i].wire=wait.wireTimestamp;
 status(wait.message.id,ChatMessage::Queued);event=toChannel?"Queued: broadcast":"Queued: waiting for delivery";dirty=true;return true;
}
void MeshRadio::repeatUnheard(uint32_t now){
 for(auto& p:pending)if(!p.active&&p.again&&int32_t(now-p.again)>=0&&!busy()){
  p.again=0;const ChatMessage* m=find(p.message.id,p.message.session);if(!m||m->heard)continue;
  p.repeat=true;p.started=false;p.active=true;p.due=now+45000;
 }
}
void MeshRadio::status(uint32_t id,ChatMessage::Status value,bool txError){for(auto& p:pending)if(p.message.game&&p.message.id==id){if(p.probe){if(value==ChatMessage::Failed)wardrive::probeFailed(id);return;}if(!dicer.delivery(id,value)&&!tour::net.delivery(id,value)&&!duels.delivery(id,value))chessNet.delivery(id,value);return;}for(unsigned i=0;i<historyCount;i++)if(history[i].protocol==2&&history[i].outgoing&&history[i].source==nodeId&&history[i].session==config.bootCounter&&history[i].id==id){if(history[i].status==ChatMessage::Delivered||history[i].status==value)return;history[i].status=value;if(value!=ChatMessage::Queued)notifications::emit(txError?notifications::TxError:value==ChatMessage::Delivered?notifications::Confirmed:value==ChatMessage::Failed?notifications::Unconfirmed:notifications::Transmitted,history[i]);saveLater(history[i]);dirty=true;break;}}
// Route of an outgoing message: the current attempt, or the one that got the ACK. Saved with the next status.
// The path: the route of a direct attempt, the one returned with a flood delivery; copies match the attempt's packet.
void MeshRadio::track(const Pending& wait,unsigned attempt,bool delivered,uint8_t pathLen,const uint8_t* path){
 if(wait.message.game||attempt>2)return;
 for(unsigned i=0;i<historyCount;i++){auto& m=history[i];if(m.protocol!=2||!m.outgoing||m.source!=nodeId||m.session!=config.bootCounter||m.id!=wait.message.id)continue;
  m.route=ChatMessage::Route(wait.route[attempt]);m.hops=wait.hops[attempt];m.tries=attempt+1;historyRevision++;
  if(!delivered){m.packet=wait.hash;m.pathLen=255;}keepPath(m,pathLen,path);
  // A flood delivery brings the path back with the ACK.
  if(delivered&&m.route==ChatMessage::RouteFlood){const Peer* p=contact(m.destination);m.hops=p&&p->pathLength!=255?p->pathLength&63:255;}
  dirty=true;break;}
}
String MeshRadio::routeText(const ChatMessage& m,bool brief) const{
 if(m.protocol!=2||m.route==ChatMessage::RouteNone||(m.outgoing&&(m.status==ChatMessage::Failed||channels::isChannel(m.destination))))return "";
 String hops=m.hops==255?String():!m.hops?String(brief?tr("direct","напр."):tr("direct","напрямую")):(brief?String(m.hops)+tr(" rpt"," ретр."):String(tr("via ","через "))+m.hops+tr(" rpt"," ретр."));
 String s=m.route==ChatMessage::RouteDirect?(hops.length()?hops:String(tr("routed","по маршруту")))
  :!m.outgoing?(hops.length()?hops:String("flood")) // incoming: how far it came
  :m.status==ChatMessage::Delivered&&hops.length()&&!brief?"flood, "+hops:String("flood");
 if(m.outgoing&&m.tries>1)s+=m.status==ChatMessage::Delivered?(brief?" #"+String(m.tries):String(tr(" · try "," · попытка "))+m.tries):" "+String(m.tries)+"/3";
 return s;
}
void MeshRadio::echo(uint32_t packet,uint8_t pathLen,const uint8_t* path){
 if(!packet||!mesh::Packet::isValidPathLen(pathLen))return;
#if MM_WARDRIVE
 wardrive::echo(packet,pathLen,path,lastSnr);
#endif
 notifications::repeatPacket(packet);
 for(unsigned i=0;i<historyCount;i++){auto& m=history[i];if(m.packet!=packet)continue;
  if(m.heard<255)m.heard++;if(m.outgoing)notifications::emit(notifications::Repeat,m);uint8_t size=(pathLen>>6)+1,count=pathLen&63;
  // The repeater it was heard from: the last hash of the copy; each one listed once, with its first SNR.
  if(count&&m.echoes<4){const uint8_t* last=path+(count-1)*size;bool known=false;for(unsigned e=0;e<m.echoes;e++)if(m.echo[e].size==size&&!memcmp(m.echo[e].hash,last,size))known=true;
   if(!known){auto& e=m.echo[m.echoes++];memset(e.hash,0,3);memcpy(e.hash,last,size);e.size=size;e.snr=int8_t(constrain(lroundf(lastSnr*4),-128,127));}}
  // Copies come in bursts: saved together a few seconds after the last one.
  saveLater(m,5000);dirty=true;return;}
}
static String hexOf(const uint8_t* b,size_t n){static const char d[]="0123456789ABCDEF";String s;s.reserve(n*2);for(size_t i=0;i<n;i++){s+=d[b[i]>>4];s+=d[b[i]&15];}return s;}
static size_t unhex(const char* s,uint8_t* out,size_t max){size_t n=0;auto v=[](char c)->int{return c>='0'&&c<='9'?c-'0':c>='A'&&c<='F'?c-'A'+10:c>='a'&&c<='f'?c-'a'+10:-1;};
 while(n<max&&s[0]&&s[1]){int a=v(s[0]),b=v(s[1]);if(a<0||b<0)break;out[n++]=a<<4|b;s+=2;}return n;}
void MeshRadio::pathJson(JsonObject j,const ChatMessage& m){
 if(m.pathLen!=255){j["path_len"]=m.pathLen;j["path"]=hexOf(m.path,min(size_t(((m.pathLen>>6)+1)*(m.pathLen&63)),sizeof(m.path)));}
 if(m.signal){j["snr"]=m.snr/4.0f;j["rssi"]=m.rssi;}
 if(m.heard)j["heard"]=m.heard;
 if(m.echoes){JsonArray a=j.createNestedArray("echoes");for(unsigned i=0;i<m.echoes;i++){JsonObject e=a.createNestedObject();e["hash"]=hexOf(m.echo[i].hash,m.echo[i].size);e["snr"]=m.echo[i].snr/4.0f;}}
}
void MeshRadio::pathRead(JsonObjectConst j,ChatMessage& m){
 uint8_t len=j["path_len"]|255;if(mesh::Packet::isValidPathLen(len)){m.pathLen=len;memset(m.path,0,sizeof(m.path));unhex(j["path"]|"",m.path,sizeof(m.path));}
 if(!j["snr"].isNull()){m.signal=true;m.snr=int8_t(constrain(lroundf((j["snr"]|0.0f)*4),-128,127));m.rssi=j["rssi"]|0;}
 m.heard=max(m.heard,uint8_t(j["heard"]|0));
 JsonArrayConst a=j["echoes"];if(!a.isNull()){m.echoes=0;for(JsonObjectConst e:a){if(m.echoes>=4)break;auto& x=m.echo[m.echoes];memset(x.hash,0,3);x.size=unhex(e["hash"]|"",x.hash,3);if(!x.size)continue;x.snr=int8_t(constrain(lroundf((e["snr"]|0.0f)*4),-128,127));m.echoes++;}}
}
// The history is written in one go once the radio has nothing to do, at most 15 s later. A write to the internal flash
// of the nRF52 stops the loop for a quarter of a second to two: at once after a transmission it lost the ACK, and
// before our own ACK it made the sender repeat. A restart and power-off write it first (flush).
void MeshRadio::saveLater(ChatMessage& m,uint32_t ms){m.saved=false;historyRevision++;saveDue=(millis()+ms)|1;if(!saveSince)saveSince=millis()|1;}
bool MeshRadio::awaiting() const{if(busy())return true;for(const auto& p:pending)if(p.active)return true;return false;}
void MeshRadio::saveTick(bool now){
 if(!saveDue)return;uint32_t t=millis(),held=t-saveSince;
 if(!now&&held<15000&&(int32_t(t-saveDue)<0||awaiting()))return;
 saveDue=saveSince=0;saveHistory();
}
bool MeshRadio::clockSet(){return time(nullptr)>=1735689600;}
static uint32_t upSeconds(){return uint32_t(millis()/1000)+1;}
// The clock was set: the messages of this boot recorded before it get their time, saved as a later row.
void MeshRadio::stampLate(){
  uint32_t now=time(nullptr),up=upSeconds();
  for(unsigned i=0;i<historyCount;i++){auto& m=history[i];if(!m.uptime||m.timestamp)continue;
    uint32_t ago=up-m.uptime;if(ago<now&&now-ago>=1735689600){m.timestamp=now-ago;saveLater(m);}}
  unstamped=0;dirty=true;
}
// After the last failed attempt a known path is reset: the next message floods and learns a new one.
void MeshRadio::tick(){
 if(unstamped&&clockSet())stampLate();
 saveTick();if(!awaiting())compactHistoryTick();
 uint32_t now=millis();
 if(recalFailed){if(now-recalAt>=5000)recalibrate();return;} // retried until the transceiver answers again
 if(ready&&!busy()&&now-lastRxAt>=600000&&now-recalAt>=600000)recalibrate();
 if(!ready)return;if(meshServer.running()){meshServer.tick();return;}if(!core)return;core->tick();remote::tick();regions::tick();netfind::tick();now=millis();
 if(netfind::running())return; // our messages wait for the saved profile
 repeatUnheard(now);
 for(auto& p:pending)if(p.active){if(!p.started){if(!busy()&&!core->startMessage(p))failed(p);break;}if(int32_t(now-p.due)>=0&&!busy()){if(p.app){p.active=false;continue;} // the app retries itself
  if(p.attempts>=3||channels::isChannel(p.message.destination)){failed(p);if(!p.message.game&&!p.repeat)event="No delivery ACK";if(!channels::isChannel(p.message.destination)){Peer* c=contact(p.message.destination);if(c&&c->pathLength!=255)resetPath(c->id);}}else if(!core->startMessage(p))failed(p);}}
 if(autoHelloDue&&int32_t(now-autoHelloDue)>=0&&!busy()){if(sendHello())autoHelloDue=0;else autoHelloDue=now+5000;}
}
bool MeshRadio::selfTest(){const mesh::LocalIdentity* self=selfIdentity(core);if(!self||(core&&!core->identitySaved)||!mesh::Utils::selfTestAES())return false;const uint8_t text[]="MeshCore: Привет";uint8_t signature[64];self->sign(signature,text,sizeof(text)-1);if(!self->verify(signature,text,sizeof(text)-1))return false;signature[0]^=1;if(self->verify(signature,text,sizeof(text)-1))return false;uint8_t secret[32]={},cipher[64],plain[64];esp_fill_random(secret,32);int n=mesh::Utils::encryptThenMAC(secret,cipher,text,sizeof(text)-1);int len=mesh::Utils::MACThenDecrypt(secret,plain,cipher,n);if(len<int(sizeof(text)-1)||memcmp(text,plain,sizeof(text)-1))return false;cipher[n-1]^=1;if(mesh::Utils::MACThenDecrypt(secret,plain,cipher,n))return false;SHA256 hmac;hmac.resetHMAC(secret,32);hmac.update(cipher+2,n-3);hmac.finalizeHMAC(secret,32,cipher,2);if(mesh::Utils::MACThenDecrypt(secret,plain,cipher,n-1))return false;return meshmesh::validUtf8(text,sizeof(text)-1);}
String MeshRadio::diagnosticFrame() const{String result;result.reserve(lastFrameSize*2);char hex[3];for(size_t i=0;i<lastFrameSize;i++){snprintf(hex,3,"%02x",lastFrame[i]);result+=hex;}return result;}
bool MeshRadio::diagnosticIngest(const uint8_t*,size_t){rejected++;return false;} // Do not bypass authenticated RF reception.
// Channels: Public first, then the joined ones from NVS (name and key; the ID follows from the key).
namespace {
// Only the joined channels are stored (NVS is small and shared with Wi-Fi, Bluetooth and the contacts):
// version, count, 8 bytes of SHA-256 of the list, then name and key of each.
struct SavedChannel {char name[channels::NameBytes+1];uint8_t secret[16];};
struct ChannelHead {uint8_t version=2,count=0,hash[8]={};};
// Channel regions (0.15.0) in a record of their own, so an older firmware still reads the list: the channel ID
// (Public: ALL) and its region, for the channels with one.
struct SavedRegion {uint64_t id;char region[31];};
constexpr size_t RegionBytes=sizeof(channels::Channel::region);
bool opens(const uint8_t key[16],const uint8_t* payload,size_t length){
 if(length<4)return false;uint8_t secret[32]={},plain[MAX_PACKET_PAYLOAD];memcpy(secret,key,16);
 return mesh::Utils::MACThenDecrypt(secret,plain,payload+1,length-1)>0;
}
}
// A stored region: "*" or a valid name; anything else reads as "" (the default).
static void storedRegion(char* dest,const char* raw){
 char r[RegionBytes];memcpy(r,raw,sizeof(r));r[sizeof(r)-1]=0;
 strcpy(dest,!strcmp(r,regions::Unscoped)||regions::normalize(r)==r?r:"");
}
void MeshRadio::loadChannels(){
 channelCount=1;channelList[0]={};strcpy(channelList[0].name,"Public");memcpy(channelList[0].secret,channels::publicSecret,16);channelList[0].id=meshmesh::Broadcast;
 Preferences p;if(!p.begin("meshmesh-mc",true)){channelPolicy::load();return;}
 size_t n=p.getBytesLength("channels");uint8_t bytes[sizeof(ChannelHead)+sizeof(SavedChannel)*(channels::Max-1)];
 if(n>=sizeof(ChannelHead)&&n<=sizeof(bytes)&&p.getBytes("channels",bytes,n)==n){
  ChannelHead head;memcpy(&head,bytes,sizeof(head));uint8_t digest[8];size_t body=n-sizeof(head);mesh::Utils::sha256(digest,8,bytes+sizeof(head),body);
  if(head.version==2&&head.count<channels::Max&&body==head.count*sizeof(SavedChannel)&&!memcmp(digest,head.hash,8))for(unsigned i=0;i<head.count;i++){
   SavedChannel saved;memcpy(&saved,bytes+sizeof(head)+i*sizeof(saved),sizeof(saved));saved.name[channels::NameBytes]=0;
   if(!channels::validName(saved.name)||channels::isPublic(saved.secret)||channel(channels::idOf(saved.secret)))continue;
   auto& c=channelList[channelCount++];c={};strcpy(c.name,saved.name);memcpy(c.secret,saved.secret,16);c.id=channels::idOf(c.secret);
  }
  memset(bytes,0,sizeof(bytes));
 }
 SavedRegion r[channels::Max];n=p.getBytesLength("ch_regions");
 if(n&&n<=sizeof(r)&&n%sizeof(SavedRegion)==0&&p.getBytes("ch_regions",r,n)==n)for(size_t i=0;i<n/sizeof(SavedRegion);i++){int k=channelIndex(r[i].id);if(k>=0)storedRegion(channelList[k].region,r[i].region);}
 p.end();channelPolicy::load();
}
bool MeshRadio::saveChannels(){
 uint8_t bytes[sizeof(ChannelHead)+sizeof(SavedChannel)*(channels::Max-1)]={};ChannelHead head;head.count=channelCount-1;
 for(unsigned i=1;i<channelCount;i++){SavedChannel saved={};strlcpy(saved.name,channelList[i].name,sizeof(saved.name));memcpy(saved.secret,channelList[i].secret,16);memcpy(bytes+sizeof(head)+(i-1)*sizeof(saved),&saved,sizeof(saved));}
 size_t body=head.count*sizeof(SavedChannel);mesh::Utils::sha256(head.hash,8,bytes+sizeof(head),body);memcpy(bytes,&head,sizeof(head));
 SavedRegion r[channels::Max]={};unsigned regionCount=0;
 for(unsigned i=0;i<channelCount;i++)if(channelList[i].region[0]){r[regionCount].id=channelList[i].id;strlcpy(r[regionCount].region,channelList[i].region,RegionBytes);regionCount++;}
 Preferences p;bool saved=p.begin("meshmesh-mc",false)&&p.putBytes("channels",bytes,sizeof(head)+body)==sizeof(head)+body;
 if(saved)saved=regionCount?p.putBytes("ch_regions",r,regionCount*sizeof(SavedRegion))==regionCount*sizeof(SavedRegion):(!p.isKey("ch_regions")||p.remove("ch_regions"));
 p.end();memset(bytes,0,sizeof(bytes));return saved;
}
bool MeshRadio::setChannelRegion(uint64_t id,const String& raw){
 int i=channelIndex(id);if(i<0)return false;String r=raw;r.trim();
 if(r.length()&&r!=regions::Unscoped){r=regions::normalize(r);if(!r.length())return false;}
 char old[RegionBytes];strcpy(old,channelList[i].region);strlcpy(channelList[i].region,r.c_str(),RegionBytes);
 if(!saveChannels()){strcpy(channelList[i].region,old);return false;}
 event="Channel region: "+String(channelList[i].name)+" "+(r.length()?r:String("default"));dirty=true;return true;
}
bool MeshRadio::scopeKey(int channel,uint8_t key[16]) const{
 int app=appLink::scope(key);if(app)return app==2; // the companion app's choice while it is linked
 const char* r=channel>=0&&channel<int(channelCount)?channelList[channel].region:"";
 if(!strcmp(r,regions::Unscoped))return false;
 if(r[0]){regions::keyOf(r,key);return true;}
 if(!config.region[0])return false;memcpy(key,config.regionKey,16);return true;
}
bool MeshRadio::sending(uint64_t id) const{for(auto& wait:pending)if(wait.active&&wait.message.destination==id)return true;return false;}
const channels::Channel* MeshRadio::channel(uint64_t id) const{int i=channelIndex(id);return i<0?nullptr:&channelList[i];}
int MeshRadio::channelIndex(uint64_t id) const{for(unsigned i=0;i<channelCount;i++)if(channelList[i].id==id)return i;return -1;}
MeshRadio::ChannelResult MeshRadio::addChannel(const String& name,const uint8_t secret[16],uint64_t* id){
 uint64_t key=channels::idOf(secret);if(id)*id=key;
 if(channel(key))return ChannelExists;
 if(!core)return ChannelUnavailable;
 if(!channels::validName(name))return ChannelBadName;
 if(channelCount>=channels::Max)return ChannelFull;
 auto& c=channelList[channelCount++];c={};strlcpy(c.name,name.c_str(),sizeof(c.name));memcpy(c.secret,secret,16);c.id=key;
 if(!saveChannels()){channelCount--;channelList[channelCount]={};return ChannelStorage;}
 core->syncChannels();
 // Its packets now open: it is no longer an unknown channel heard on air.
 uint8_t hash=channels::hashOf(secret);for(unsigned i=0;i<heardCount;)if(heard[i].hash==hash){memmove(heard+i,heard+i+1,sizeof(HeardChannel)*(heardCount-i-1));heardCount--;}else i++;
 event="Channel added: "+name;dirty=true;return ChannelAdded;
}
MeshRadio::ChannelResult MeshRadio::joinHashtag(const String& raw,uint64_t* id){
 String tag=channels::hashtag(raw);if(!tag.length())return ChannelBadName;uint8_t key[16];channels::hashtagSecret(tag,key);return addChannel(tag,key,id);
}
MeshRadio::ChannelResult MeshRadio::joinLink(const String& text,uint64_t* id){
 String name,region;uint8_t key[16];if(!channels::parseLink(text,name,key,&region))return ChannelBadLink;
 // Public keeps its name; any other name is the sender's choice. A newly joined channel takes the link's region.
 uint64_t added;ChannelResult r=addChannel(channels::isPublic(key)?String("Public"):name,key,&added);if(id)*id=added;
 if(r==ChannelAdded&&regions::normalize(region).length())setChannelRegion(added,region);
 return r;
}
MeshRadio::ChannelResult MeshRadio::createChannel(const String& name,uint64_t* id){
 if(!channels::validName(name))return ChannelBadName;uint8_t key[16];
 do esp_fill_random(key,16);while(channels::isPublic(key));
 ChannelResult r=addChannel(name,key,id);memset(key,0,16);return r;
}
// The name is this node's own label. A hashtag channel keeps its name: the key comes from it.
bool MeshRadio::renameChannel(uint64_t id,const String& name){
 int i=channelIndex(id);if(i<=0||!channels::validName(name)||channels::isHashtag(channelList[i]))return false;
 channels::Channel old=channelList[i];strlcpy(channelList[i].name,name.c_str(),sizeof(channelList[i].name));
 if(!saveChannels()){channelList[i]=old;return false;}
 if(core)core->syncChannels();event="Channel renamed: "+name;dirty=true;return true;
}
bool MeshRadio::removeChannel(uint64_t id){
 int i=channelIndex(id);if(i<=0||!core||sending(id))return false;
 channels::Channel old=channelList[i];memmove(channelList+i,channelList+i+1,sizeof(channels::Channel)*(channelCount-i-1));channelCount--;channelList[channelCount]={};
 if(!saveChannels()){memmove(channelList+i+1,channelList+i,sizeof(channels::Channel)*(channelCount-i));channelList[i]=old;channelCount++;return false;}
 core->syncChannels();event="Channel removed: "+String(old.name);dirty=true;return true;
}
bool MeshRadio::sendInvite(uint64_t contact,uint64_t id){
 const channels::Channel* c=channel(id);if(!c||channels::isChannel(contact))return false;
 String link=channels::link(*c);if(link.length()>messageLimit(contact))link=channels::link(*c,true);
 if(link.length()>messageLimit(contact)){event="Channel name too long for an invitation";dirty=true;return false;}
 return sendMessage(link,contact);
}
// Group packets nobody here can open: counted per hash byte (once per packet, not per relay), the last six
// kept for hashtags typed later, and tried against the common hashtags.
void MeshRadio::noteChannel(const uint8_t* payload,size_t length,uint32_t packetHash){
 for(uint32_t seen:seenGroup)if(seen==packetHash)return;seenGroup[nextSeenGroup]=packetHash;nextSeenGroup=(nextSeenGroup+1)%16;
 uint8_t hash=payload[0];HeardChannel* h=nullptr;for(unsigned i=0;i<heardCount;i++)if(heard[i].hash==hash)h=&heard[i];
 if(!h){if(heardCount<8)h=&heard[heardCount++];else{h=&heard[0];for(unsigned i=1;i<heardCount;i++)if(heard[i].at<h->at)h=&heard[i];}*h={};h->hash=hash;}
 if(h->packets<65535)h->packets++;h->at=millis();
 auto& s=samples[nextSample];nextSample=(nextSample+1)%6;heardSamples=min(heardSamples+1,6u);s.length=min(length,sizeof(s.data));memcpy(s.data,payload,s.length);
 if(!h->name[0])for(unsigned i=0;i<channels::commonTagCount;i++){
  static uint8_t tagHash[64];static bool hashed=false;
  if(!hashed){for(unsigned k=0;k<channels::commonTagCount&&k<64;k++){uint8_t key[16];channels::hashtagSecret(channels::commonTags[k],key);tagHash[k]=channels::hashOf(key);}hashed=true;}
  if(i>=64||tagHash[i]!=hash)continue;uint8_t key[16];channels::hashtagSecret(channels::commonTags[i],key);
  if(opens(key,payload,length)){strlcpy(h->name,channels::commonTags[i],sizeof(h->name));break;}
 }
 dirty=true;
}
int MeshRadio::probeHashtag(const String& raw){
 String tag=channels::hashtag(raw);if(!tag.length())return -1;uint8_t key[16];channels::hashtagSecret(tag,key);uint8_t hash=channels::hashOf(key);int opened=0;
 for(unsigned i=0;i<heardSamples;i++)if(samples[i].length&&samples[i].data[0]==hash&&opens(key,samples[i].data,samples[i].length))opened++;
 if(opened)for(unsigned i=0;i<heardCount;i++)if(heard[i].hash==hash)strlcpy(heard[i].name,tag.c_str(),sizeof(heard[i].name));
 return opened;
}
static_assert(MAX_GROUP_CHANNELS>=channels::Max,"MAX_GROUP_CHANNELS in platformio.ini holds channels::Max");

#include "Companion.inc"
#include "Remote.inc"
#include "RegionSearch.inc"
#include "NetFind.inc"
