// What the radio layer calls outside itself: no games, sheets, server roles, wardrive or screens here.
void Hardware::beep(){}bool Hardware::gpsFix(){return false;}bool Hardware::setUtc(uint32_t,const char*,bool){return true;}
bool Config::save(){return true;}String applySettings(JsonObjectConst){return "OK";}String executeCommand(const String&){return "OK";}uint32_t blePin(){return 123456;}
void powerRadioIrq(){}
ChessNet chessNet;bool ChessNet::receive(uint64_t,const char*,const char*){return false;}void ChessNet::delivery(uint32_t,uint8_t){}
DuelNet duels;bool DuelNet::receive(uint64_t,const char*,const char*){return false;}bool DuelNet::delivery(uint32_t,uint8_t){return false;}bool DuelNet::playsWith(uint64_t) const{return false;}
namespace dice{bool Dicer::receive(uint64_t,const char*,const char*){return false;}bool Dicer::delivery(uint32_t,uint8_t){return false;}}
dice::Dicer dicer;
namespace tour{Net net;bool Net::receive(uint64_t,const char*,const char*){return false;}bool Net::delivery(uint32_t,uint8_t){return false;}}
namespace ledger{Ledger exchange;bool Ledger::receive(uint64_t,const char*,const char*){return false;}}
namespace wardrive{bool running(){return false;}bool position(int32_t&,int32_t&,bool&){return false;}void heard(uint32_t,uint8_t,bool,uint8_t,const uint8_t*,const uint8_t*,size_t,float,float){}
void echo(uint32_t,uint8_t,const uint8_t*,float){}void probeSent(uint32_t,uint32_t){}void probeFailed(uint32_t){}}
bool MeshServer::begin(uint8_t,mesh::Radio&,mesh::MillisecondClock&,mesh::RNG&,mesh::RTCClock&,mesh::PacketManager&,mesh::MeshTables&,const mesh::LocalIdentity&){return false;}
bool MeshServer::room() const{return false;}void MeshServer::tick(){}void MeshServer::flush(){}bool MeshServer::advertise(bool){return false;}const mesh::LocalIdentity* MeshServer::identity() const{return nullptr;}
// Texts are English; fonts, translations and the generator of the Crypto library stay out.
const char* trKey(const char* en,const char*,uint32_t){return en;}
uint32_t utf8Next(const String& s,unsigned& i){uint8_t c=s[i++];if(c<0x80)return c;int more=c>=0xf0?3:c>=0xe0?2:1;uint32_t v=c&(0x3f>>more);while(more--&&i<s.length())v=v<<6|(uint8_t(s[i++])&0x3f);return v;}
#include <RNG.h>
RNGClass::RNGClass(){}RNGClass::~RNGClass(){}void RNGClass::rand(uint8_t* b,size_t n){esp_fill_random(b,n);}RNGClass RNG;
int16_t u8g2_DrawGlyph(u8g2_font_t*,int16_t,int16_t,uint16_t){return 0;}uint16_t U8G2_FOR_ADAFRUIT_GFX::utf8_next(uint8_t){return 0;}
