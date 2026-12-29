#if defined(MM_NRF52)
#pragma GCC optimize("Os") // 1 MB flash: not speed-critical (AGENTS.md, "Языки")
#endif
#include "Config.h"
#include <esp_system.h>
#if !defined(MM_NRF52)
#include <nvs_flash.h>
#endif
#include <bootloader_random.h>
#include <Mm1Packet.h>
#include "Regions.h"
#include "App.h"
Config config;
bool Config::valid() const {
  return isfinite(frequency) && band(frequency) &&
    (bandwidth==62.5f || bandwidth==125.0f || bandwidth==250.0f || bandwidth==500.0f) &&
    sf>=MM_MIN_SF && sf<=12 && cr>=5 && cr<=8 && power>=0 && power<=MM_MAX_POWER && hops<=7 && pathHash>=1 && pathHash<=3 && brightness>=10 &&
    (autoLock==0 || (autoLock>=30&&autoLock<=600)) && (dimAfter==0||(dimAfter>=10&&dimAfter<=600)) && utcOffset>=-720&&utcOffset<=840&&utcOffset%15==0 &&
    notifyLed<=2 && notifyWake<=2 && notifyPopup<=2 && strnlen(notifyWords,sizeof notifyWords)<sizeof notifyWords && meshmesh::validUtf8((const uint8_t*)notifyWords,strlen(notifyWords)) &&
    strnlen(name,sizeof(name))>0 && strnlen(name,sizeof(name))<sizeof(name) && strnlen(region,sizeof(region))<sizeof(region) &&
    meshmesh::validUtf8((const uint8_t*)region,strlen(region)) &&
    meshmesh::validUtf8((const uint8_t*)name,strlen(name));
}
void Config::load() {
#if !defined(MM_NRF52)
  // An NVS partition that nvs_flash_init cannot open holds nothing readable: erased, so the node gets a key and
  // settings again. A Heltec V3 left one after writes lost under the QIO flash driver (before 0.5.1); NimBLE
  // aborts on it when Bluetooth starts.
  esp_err_t nvs=nvs_flash_init();
  if(nvs!=ESP_OK){Serial.printf("NVS unreadable (%s); erased, settings and key start anew\n",esp_err_to_name(nvs));nvs_flash_erase();nvs_flash_init();}
#endif
  Preferences p; if(!p.begin("meshmesh",false)) {bootCounter=0;Serial.println("ERR NVS unavailable; TX disabled");return;}
  p.getString("name",name,sizeof(name));
  if(!name[0]) strcpy(name,MM_NODE_NAME);
  frequency=p.getFloat("freq",868.731f); bandwidth=p.getFloat("bw",62.5f);
  sf=p.getUChar("sf",8); cr=p.getUChar("cr",6); power=p.getChar("power",10);
  hops=p.getUChar("hops",3); pathHash=p.getUChar("path_hash",2); relay=p.getBool("relay",true); gps=p.getBool("gps",MM_GPS_DEFAULT);
  sound=p.getBool("sound",true); batteryVolts=p.getBool("bat_v",false); brightness=p.getUChar("light",180);
  autoLock=p.getUShort("lock",90);dimAfter=p.getUShort("dim",30);lockDetails=p.getBool("lock_txt",true);
  notifyLed=p.getUChar("n_led",notifyLed);if(notifyLed>2)notifyLed=1;
  notifyWake=p.getUChar("n_wake",notifyWake);if(notifyWake>2)notifyWake=0;
  notifyPopup=p.getUChar("n_popup",notifyPopup);if(notifyPopup>2)notifyPopup=1;
  notifyFailed=p.getBool("n_failed",false);p.getString("n_words",notifyWords,sizeof notifyWords);if(!meshmesh::validUtf8((const uint8_t*)notifyWords,strlen(notifyWords)))notifyWords[0]=0;
  utcOffset=p.getShort("utc_offset",180);
  // 0.24.0: two bytes of path hash by default; boards still on the old default of one byte move to two, once.
  if(!p.isKey("path_hash2")){if(pathHash==1){pathHash=2;p.putUChar("path_hash",pathHash);}p.putBool("path_hash2",true);}
  strlcpy(apps,p.getString("apps","").c_str(),sizeof apps);
  if(!p.isKey("apps2")){if(appsOldDefault(apps)){apps[0]=0;p.putString("apps","");}p.putBool("apps2",true);} // 0.24.0: the new default order
  if(!p.isKey("apps3")){char was[sizeof apps];strlcpy(was,apps,sizeof was);appsAddGames(apps,sizeof apps);if(strcmp(was,apps))p.putString("apps",apps);p.putBool("apps3",true);} // 0.33.0: the games folder
  strlcpy(region,p.getString("region","").c_str(),sizeof region);
  if(!region[0])memset(regionKey,0,16);else if(p.getBytesLength("region_key")!=16||p.getBytes("region_key",regionKey,16)!=16)regions::keyOf(region,regionKey);
  // Language: "lang" since 0.3.7; older versions kept only "russian".
  lang=p.isKey("lang")?p.getUChar("lang",LangEn):p.getBool("russian",false)?LangRu:LangEn;
  if(!langAvailable(lang))lang=LangEn; // not in this image (nRF52): English until an image with it is installed
  // The site installer's choice applies once per installation; afterwards Settings decide.
  String chosen=installLanguage();if(chosen.length()&&langAvailable(langFromCode(chosen))&&p.getString("inst_lang","")!=chosen){lang=langFromCode(chosen);p.putUChar("lang",lang);p.putString("inst_lang",chosen);}
  role=p.getUChar("role",RoleNormal);if(role>=RoleCount)role=RoleNormal;
  if(p.getBytesLength("key")==32) p.getBytes("key",key,32);
  else {bootloader_random_enable();esp_fill_random(key,32);bootloader_random_disable();p.putBytes("key",key,32);}
  blePin=p.getUInt("ble_pin",0);
  // Bluetooth is on unless switched off, as in other mesh firmware: the board stays reachable from a phone.
  // A repeater or room starts with it off (light sleep needs it off) until the user turns it on.
  bleOn=p.isKey("ble_on")?p.getBool("ble_on",false):role==RoleNormal;
  if(blePin<100000||blePin>999999){uint8_t e[3];bootloader_random_enable();esp_fill_random(e,3);bootloader_random_disable();blePin=100000+(uint32_t(e[0])<<16|uint32_t(e[1])<<8|e[2])%900000;p.putUInt("ble_pin",blePin);}
  bootCounter=p.getUInt("boot",0)+1;
  if(!bootCounter || p.putUInt("boot",bootCounter)!=sizeof(bootCounter)) {bootCounter=0;Serial.println("ERR boot counter; TX disabled");}
  if(p.getBytesLength("radio_prev")==sizeof previous)p.getBytes("radio_prev",&previous,sizeof previous);
  netAuto=p.getBool("net_auto",true);doubleBack=p.getBool("dbl_back",false);channelRetry=p.getBool("ch_retry",true);flip=p.getBool("flip",false);
  rxBoost=p.getBool("rx_boost",true);lna=p.getBool("fem_lna",true);
  p.end();
  {Config c=*this;c.setRadio(previous);if(!previous.set()||!c.valid()||sameRadio(previous))previous=RadioProfile();}
  if(!valid()) {frequency=868.731f;bandwidth=62.5f;sf=8;cr=6;power=10;hops=3;pathHash=2;strcpy(name,"MeshMesh");region[0]=0;memset(regionKey,0,16);}
}
bool Config::save() {
  Preferences p; if(!p.begin("meshmesh",false)) return false;
#if defined(MM_NRF52)
  if(!p.beginBatch())return false;
#endif
  p.putUChar("n_led",notifyLed);p.putUChar("n_wake",notifyWake);p.putUChar("n_popup",notifyPopup);p.putBool("n_failed",notifyFailed);p.putString("n_words",notifyWords);
  const RadioProfile kept=trial.set()?trial:radio(); // a test is not saved
  p.putString("name",name); p.putFloat("freq",kept.frequency); p.putFloat("bw",kept.bandwidth);
  p.putUChar("sf",kept.sf); p.putUChar("cr",kept.cr);
  if(previous.set())p.putBytes("radio_prev",&previous,sizeof previous);else if(p.isKey("radio_prev"))p.remove("radio_prev");
  p.putBool("net_auto",netAuto);p.putBool("dbl_back",doubleBack);p.putBool("ch_retry",channelRetry);p.putBool("rx_boost",rxBoost);p.putBool("fem_lna",lna);
#if defined(MM_FLIP)
  p.putBool("flip",flip);
#endif
  
  p.putChar("power",power); p.putUChar("hops",hops); p.putUChar("path_hash",pathHash);
  p.putBool("relay",relay);p.putBool("gps",gps);p.putBool("sound",sound);p.putBool("bat_v",batteryVolts);p.putUChar("lang",lang);p.putBool("russian",lang==LangRu);
  p.putUChar("light",brightness);p.putUShort("lock",autoLock);p.putUShort("dim",dimAfter);p.putBool("lock_txt",lockDetails);p.putShort("utc_offset",utcOffset);p.putString("apps",apps);p.putBytes("key",key,32);
  if(region[0]){p.putString("region",region);p.putBytes("region_key",regionKey,16);}else{p.remove("region");p.remove("region_key");}
  bool saved=true;
#if defined(MM_NRF52)
  saved=p.commitBatch();
#endif
  p.end();return saved;
}
bool Config::saveRole(uint8_t next){if(next>=RoleCount)return false;Preferences p;if(!p.begin("meshmesh",false))return false;bool saved=p.putUChar("role",next)==1;p.end();return saved;} // config.role keeps the running role
void Config::saveBle(bool on){if(bleOn==on)return;bleOn=on;Preferences p;if(p.begin("meshmesh",false)){p.putBool("ble_on",on);p.end();}}
String Config::keyHex() const {String s; s.reserve(64);char b[3];for(auto v:key) {snprintf(b,3,"%02x",v);s+=b;}return s;}
bool Config::setKey(const String& text) {
  if(text.length()!=64) return false;
  uint8_t next[32];
  for(int i=0;i<32;i++) {
    unsigned value=0;
    for(int j=0;j<2;j++) {char c=text[i*2+j];int n=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;if(n<0)return false;value=value*16+n;}
    next[i]=value;
  }
  memcpy(key,next,32);return true;
}
