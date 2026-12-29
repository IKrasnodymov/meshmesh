#if defined(MM_NRF52)
#pragma GCC optimize("Os") // 1 MB flash: the USB and web commands and their JSON are not speed-critical (the rest of the nRF52 image is -O2)
#endif
#include "HistoryJson.h"
#include "Version.h"
#include <Utils.h>
#include <esp_ota_ops.h>
#include <esp_system.h>
#include "App.h"
#include "Companion.h"
#include "Remote.h"
#include "MeshRadio.h"
#include "Hardware.h"
#include "Maps.h"
#include "Navigation.h"
#include "Radar.h"
#include "Internet.h"
#include "ChessNet.h"
#include "Duel.h"
#include "ChessTour.h"
#include "MeshServer.h"
#include "Pet.h"
#include "Dice.h"
#include "Power.h"
#include "Regions.h"
#include "NetFind.h"
#include "Notifications.h"
#include "ChannelPolicy.h"
#include "QuickSend.h"
#include "People.h"
#include "Wardrive.h"
#include <LittleFS.h>
#if !defined(MM_NRF52)
#include <nvs.h>
#include "Storage.h"
#endif
#include <time.h>
String statusJson() {
  StaticJsonDocument<3072> d;
  d["version"]=MESHMM_VERSION;d["revision"]=MESHMM_REVISION;
  d["board"]=MM_BOARD_ID;d["board_name"]=MM_BOARD_NAME;d["max_power"]=MM_MAX_POWER;d["sf_min"]=MM_MIN_SF;
#if defined(MM_COMPACT)
  d["family"]="compact";d["button"]=MM_BUTTON;
#else
  d["family"]="full";
#endif
  {static const int absent[]={MM_ABSENT -1};JsonArray a=d.createNestedArray("absent");for(int i:absent)if(i>=0)a.add(i);}
  d["firmware"]=MESHMM_FIRMWARE;d["role"]=roleName(config.role);d["node"]=meshRadio.idText(meshRadio.nodeId);d["name"]=config.name;d["network"]=meshRadio.networkId;
  char buildHash[65];mesh::Utils::toHex(buildHash,esp_ota_get_app_description()->app_elf_sha256,32);d["build_sha256"]=buildHash;d["protocol"]="MeshCore";d["public_key"]=meshRadio.publicKeyText();d["channel"]="Public";d["channels"]=meshRadio.channelCount;d["public_message_limit"]=meshRadio.messageLimit();d["unix_time"]=int64_t(time(nullptr));d["clock_source"]=hardware.clockSource;d["clock_age_seconds"]=hardware.clockAge()/1000;d["clock_conflict"]=hardware.clockConflict;d["uptime"]=millis()/1000;d["boot"]=config.bootCounter;d["reset_reason"]=int(esp_reset_reason());d["heap"]=ESP.getFreeHeap();d["psram"]=ESP.getFreePsram();d["cpu_mhz"]=powerMhz();d["sleeps"]=powerSleeps();d["sleep_ms"]=powerSleptMs();d["slow_ms"]=powerSlowMs();
#if !defined(MM_NRF52)
  d["heap_max_block"]=ESP.getMaxAllocHeap(); // the largest internal-RAM allocation: what a board without PSRAM can still answer
#endif
  d["history_count"]=meshRadio.historyCount;d["history_rev"]=meshRadio.historyRevision;d["idle_waits"]=powerIdleWaits();d["idle_wait_ms"]=powerIdleMs();d["idle_radio_events"]=powerRadioEvents();
  {int way=powerOnWay();d["power_on"]=way>=0?"button":way==-2?"power_key":"reset";
#if defined(MM_BOARD_TDECK)
  if(way>=0)d["power_button"]="trackball";
#else
  if(way>=0)d["power_button"]=MM_BUTTON;
#endif
  } // "poweroff": what turns the board on again
  d["radio"]=meshRadio.ready;d["radio_error"]=meshRadio.radioError;d["tx"]=meshRadio.txCount;d["radio_recal"]=meshRadio.recalibrations;d["rx"]=meshRadio.rxCount;d["rejected"]=meshRadio.rejected;d["tx_waits"]=meshRadio.txWaits;d["rx_stale"]=meshRadio.staleFlags;d["relayed"]=meshRadio.relayed;d["contacts_replaced"]=meshRadio.replaced;d["contacts_saved"]=meshRadio.contactsSaved;d["autoadd"]=meshRadio.autoAdd;d["max_contacts"]=MAX_CONTACTS;
  d["diagnostic_rx"]=meshRadio.diagnosticRx;d["rssi"]=meshRadio.lastRssi;d["snr"]=meshRadio.lastSnr;d["keyboard"]=hardware.keyboardOk;d["key_count"]=hardware.keyCount;d["last_key"]=hardware.lastKey;
  d["battery_mv"]=hardware.batteryMv;d["sd"]=hardware.sdOk;d["storage"]=hardware.fsOk;d["rtc"]=hardware.rtcOk;d["rtc_valid"]=hardware.rtcValid;
  d["compass"]=hardware.compassOk;d["compass_sample"]=hardware.compassSample;d["imu"]=hardware.imuOk;d["imu_sample"]=hardware.imuSample;
  d["gps_on"]=config.gps;d["gps_bytes"]=hardware.gpsBytes;d["gps_sentences"]=hardware.gps.passedChecksum();d["gps_fix"]=hardware.gpsFix();d["satellites"]=hardware.gps.satellites.value();
  if(d["gps_fix"].as<bool>()) {d["latitude"]=hardware.gps.location.lat();d["longitude"]=hardware.gps.location.lng();}
  JsonArray a=d.createNestedArray("mag");for(float n:hardware.mag)a.add(n);a=d.createNestedArray("accel");for(float n:hardware.accel)a.add(n);
  d["clock_trusted"]=hardware.clockTrusted;d["busy"]=meshRadio.busy();if(meshRadio.lastRxAt)d["rx_age"]=(millis()-meshRadio.lastRxAt)/1000;
#if !defined(MM_NRF52)
  {nvs_stats_t nvs;if(nvs_get_stats(nullptr,&nvs)==ESP_OK){d["nvs_used"]=nvs.used_entries;d["nvs_free"]=nvs.free_entries;}} // 32-byte entries; the contacts no longer live there
  d["ble_sleep"]=powerBleSleep();d["chip_temp"]=int(lroundf(temperatureRead())); // % of the time the Bluetooth radio slept lately; the chip's own sensor
#endif
  d["quick_send"]=true;d["people_counter"]=true;d["wardrive"]=bool(MM_WARDRIVE);d["notification_dropped"]=notifications::dropped();
#if defined(MM_COMPACT)
  d["notification_led"]=pins::led>=0;
#else
  d["notification_led"]=false;
#endif
  d["event"]=meshRadio.event;d["wifi"]=portalActive();
#if defined(MM_NRF52)
  d["wifi_radio"]=false; // nRF52: no Wi-Fi; the page arrives through the app over BLE or USB
  {String l;for(int i=0;i<LangCount;i++)if(langAvailable(i))l+=String(l.length()?" ":"")+langCodes[i];d["langs"]=l;} // the screen languages of this image
  {String m;if(MM_CHESS)m+="chess";if(MM_PET)m+=String(m.length()?" ":"")+"pet";if(MM_DICE)m+=String(m.length()?" ":"")+"dice";if(MM_WARDRIVE)m+=String(m.length()?" ":"")+"wardrive";if(MM_CHECKERS)m+=String(m.length()?" ":"")+"checkers";if(MM_SEA)m+=String(m.length()?" ":"")+"sea";d["modules"]=m;} // optional modules in this image (Modules.h)
#endif
  d["internet"]=internet.online();d["ble"]=bleActive();d["companion"]=companion::connected();String s;if(!s.reserve(measureJson(d)))return "ERR reply memory";serializeJson(d,s);return s;
}
String messagesJson() {
  // Do not reserve a 32 KB JSON pool in addition to the serialized history on small nRF52 heaps.
  // Measure first so allocation failure is an explicit error, never a misleading empty array.
  StaticJsonDocument<1024> d;
  auto record=[&](unsigned i){historyJsonRecord(d,meshRadio.history[i]);};
  size_t bytes=2;
  for(unsigned i=0;i<meshRadio.historyCount;i++){record(i);if(d.overflowed())return "ERR history JSON capacity";bytes+=measureJson(d)+(i?1:0);}
  String s;if(!s.reserve(bytes))return "ERR history response memory";s+='[';
  for(unsigned i=0;i<meshRadio.historyCount;i++){record(i);if(i)s+=',';serializeJson(d,s);}
  s+=']';if(s.length()!=bytes)return "ERR history response truncated";return s;
}
// One node at a time into a string of the exact size: the pool of the whole list with a growing string did not fit
// the nRF52 heap at 24 contacts, and the reply arrived cut off.
static void nodeJson(JsonDocument& j,const Peer& p){j.clear();char key[65];mesh::Utils::toHex(key,p.publicKey,32);j["public_key"]=key;j["type"]=p.type;j["heard"]=p.heard;j["path_length"]=p.pathLength;j["id"]=meshRadio.idText(p.id);j["name"]=p.name;j["rssi"]=p.rssi;j["snr"]=p.snr;if(p.heard)j["age_seconds"]=(millis()-p.seen)/1000;else j["age_seconds"]=nullptr;j["hops"]=p.hops;j["position"]=p.position;if(p.position){j["latitude"]=p.latitude;j["longitude"]=p.longitude;}}
String nodesJson(){
  StaticJsonDocument<768> j;size_t bytes=2;for(unsigned i=0;i<meshRadio.peerCount;i++){nodeJson(j,meshRadio.peers[i]);bytes+=measureJson(j)+2;} // +2: the comma and an age that gains a digit
  String s;if(!s.reserve(bytes))return "ERR nodes memory";s+='[';
  for(unsigned i=0;i<meshRadio.peerCount;i++){nodeJson(j,meshRadio.peers[i]);if(i)s+=',';serializeJson(j,s);}
  s+=']';return s;
}
String channelsJson(bool secrets){
  DynamicJsonDocument d(6144);d["max"]=channels::Max;JsonArray a=d.createNestedArray("channels");
  for(unsigned i=0;i<meshRadio.channelCount;i++){const auto& c=meshRadio.channelList[i];JsonObject j=a.createNestedObject();bool open=!i||channels::isHashtag(c);
   j["id"]=meshRadio.idText(c.id);j["name"]=c.name;j["kind"]=!i?"public":open?"hashtag":"private";char hash[3];snprintf(hash,3,"%02X",channels::hashOf(c.secret));j["hash"]=hash;
   if(secrets||open)j["link"]=channels::link(c);j["region"]=c.region;JsonObject policy=j.createNestedObject("policy");policy["led"]=c.policy.led;policy["wake"]=c.policy.wake;policy["popup"]=c.policy.popup;policy["priority"]=c.policy.priority;policy["device_limit"]=c.policy.deviceLimit;policy["app_limit"]=c.policy.appLimit;}
  a=d.createNestedArray("heard");
  for(unsigned i=0;i<meshRadio.heardCount;i++){const auto& h=meshRadio.heard[i];JsonObject j=a.createNestedObject();char hash[3];snprintf(hash,3,"%02X",h.hash);j["hash"]=hash;j["packets"]=h.packets;j["age"]=(millis()-h.at)/1000;if(h.name[0])j["name"]=h.name;}
  d["samples"]=meshRadio.heardSamples;d["region"]=config.region;
  {StaticJsonDocument<1024> r;if(!deserializeJson(r,regions::json()))d["regions"]=r.as<JsonObjectConst>();} // the last region search
  String s;if(!s.reserve(measureJson(d)))return "ERR reply memory";serializeJson(d,s);return s;
}
// Replies: "OK channel added|exists ID", "OK ..." or "ERR <reason>: ..." (the page translates the reason).
String channelCommand(JsonObjectConst v){
  String action=v["action"]|"";
  auto id=[](const char* text,uint64_t& out){String s=text?text:"";if(s=="ALL"){out=meshmesh::Broadcast;return true;}char* e=nullptr;out=strtoull(s.c_str(),&e,16);return s.length()&&s.length()<=16&&e&&!*e&&out;};
  if(action=="add"){
    if(config.role!=RoleNormal||!meshRadio.ready)return "ERR mode: channels need the normal mode and a working radio";
    MeshRadio::ChannelResult r;uint64_t added=0;
    if(v.containsKey("hashtag"))r=meshRadio.joinHashtag(v["hashtag"]|"",&added);
    else if(v.containsKey("link"))r=meshRadio.joinLink(v["link"]|"",&added);
    else if(v.containsKey("create"))r=meshRadio.createChannel(v["create"]|"",&added);
    else if(v.containsKey("key")){uint8_t key[16];if(!channels::parseKey(v["key"]|"",key))return "ERR key: 32 hexadecimal digits or base64 of 16 bytes";r=meshRadio.addChannel(v["name"]|"",key,&added);memset(key,0,16);}
    else return "ERR channel add: hashtag, link, create or name+key";
    switch(r){
    case MeshRadio::ChannelAdded:return "OK channel added "+meshRadio.idText(added);
    case MeshRadio::ChannelExists:return "OK channel exists "+meshRadio.idText(added);
    case MeshRadio::ChannelFull:return "ERR full: "+String(channels::Max)+" channels at most, Public included";
    case MeshRadio::ChannelBadName:return "ERR name: 1-31 bytes of UTF-8";
    case MeshRadio::ChannelBadKey:return "ERR key: 32 hexadecimal digits or base64 of 16 bytes";
    case MeshRadio::ChannelBadLink:return "ERR link: meshcore://channel/add?name=...&secret=<32 hex>";
    case MeshRadio::ChannelUnavailable:return "ERR mode: channels need the normal mode and a working radio";
    default:return "ERR storage: channel not saved";
    }
  }
  if(action=="policy"){uint64_t c;if(!id(v["channel"],c))return "ERR channel ID";return channelPolicy::set(c,v);}
  if(action=="remove"){uint64_t c;if(!id(v["channel"],c))return "ERR channel ID";if(c==meshmesh::Broadcast)return "ERR public: Public stays";if(!meshRadio.channel(c))return "ERR unknown channel";if(meshRadio.sending(c))return "ERR busy: a message to this channel is being sent";return meshRadio.removeChannel(c)?"OK channel removed":"ERR storage: channel list not saved";}
  if(action=="rename"){uint64_t c;if(!id(v["channel"],c)||!meshRadio.channel(c))return "ERR unknown channel";if(c==meshmesh::Broadcast||channels::isHashtag(*meshRadio.channel(c)))return "ERR fixed: Public and hashtag channels keep their names";
    String name=v["name"]|"";name.trim();if(!channels::validName(name))return "ERR name: 1-31 bytes of UTF-8";return meshRadio.renameChannel(c,name)?"OK channel renamed":"ERR storage: channel list not saved";}
  if(action=="invite"){uint64_t c,to;if(!id(v["channel"],c)||!meshRadio.channel(c))return "ERR unknown channel";if(!id(v["to"],to)||channels::isChannel(to))return "ERR node ID";
    if(channels::link(*meshRadio.channel(c),true).length()>meshRadio.messageLimit(to))return "ERR long: the channel name is too long for an invitation";
    return meshRadio.sendInvite(to,c)?"OK invitation queued":"ERR send: contact unknown, queue full or radio offline";}
  if(action=="probe"){String tag=channels::hashtag(v["hashtag"]|"");if(!tag.length())return "ERR name: 1-31 bytes of UTF-8";int n=meshRadio.probeHashtag(tag);uint8_t key[16];channels::hashtagSecret(tag,key);
    StaticJsonDocument<192>d;d["name"]=tag;char hash[3];snprintf(hash,3,"%02X",channels::hashOf(key));d["hash"]=hash;d["opened"]=n;d["samples"]=meshRadio.heardSamples;d["joined"]=meshRadio.channel(channels::idOf(key))!=nullptr;String s;if(!s.reserve(measureJson(d)))return "ERR reply memory";serializeJson(d,s);return s;}
  if(action=="region"){uint64_t c;if(!id(v["channel"],c)||!meshRadio.channel(c))return "ERR unknown channel";
    return meshRadio.setChannelRegion(c,v["region"]|"")?"OK channel region saved":"ERR region: letters, digits and '-', up to 30 bytes; \"\" default, \"*\" none";}
  if(action=="regions"){if(config.role!=RoleNormal)return "ERR mode: the region search needs the normal mode";return regions::find()?"OK region search started":"ERR radio: the region search needs a working radio";}
  return "ERR channel action add|remove|rename|invite|probe|policy|region|regions";
}
namespace {
// How applySettings treats a change of the shared radio parameters: an ordinary change remembers the profile
// before it (config.previous); a test (radio try) keeps the saved one in config.trial; a revert ends the test.
enum RadioWrite:uint8_t {WriteNormal,WriteTry,WriteRevert} radioWrite=WriteNormal;
void profileJson(JsonObject o,const RadioProfile& r){o["frequency"]=r.frequency;o["bandwidth"]=r.bandwidth;o["sf"]=r.sf;o["cr"]=r.cr;}
}
String configJson(bool includeKey) {
  DynamicJsonDocument d(2560);d["name"]=config.name;d["frequency"]=config.frequency;d["bandwidth"]=config.bandwidth;d["sf"]=config.sf;d["cr"]=config.cr;d["power"]=config.power;
  d["hops"]=config.hops;d["path_hash"]=config.pathHash;d["relay"]=config.relay;d["gps"]=config.gps;d["sound"]=config.sound;d["battery_volts"]=config.batteryVolts;d["lang"]=langCodes[config.lang<LangCount?config.lang:0];d["russian"]=config.lang==LangRu;d["brightness"]=config.brightness;if(includeKey)d["key"]=config.keyHex();
  d["auto_lock"]=config.autoLock;d["dim_after"]=config.dimAfter;d["lock_details"]=config.lockDetails;
  d["notify_led"]=config.notifyLed;d["notify_wake"]=config.notifyWake;d["notify_popup"]=config.notifyPopup;d["notify_failed"]=config.notifyFailed;d["notify_words"]=config.notifyWords;
  d["utc_offset"]=config.utcOffset;d["apps"]=appsText(config.apps);d["region"]=config.region;d["net_auto"]=config.netAuto;d["channel_retry"]=config.channelRetry;
  if(radioRxBoostAdjustable())d["rx_boost"]=config.rxBoost;if(radioLnaAdjustable())d["lna"]=config.lna;
#if defined(MM_FLIP)
  d["flip"]=config.flip;
#endif
#if defined(MM_ONE_BUTTON)
  d["double_back"]=config.doubleBack; // the page shows the switch only where the board has it
#endif
  if(config.previous.set())profileJson(d.createNestedObject("radio_prev"),config.previous);
  if(config.trial.set())profileJson(d.createNestedObject("radio_trial"),config.trial);
  String s;if(!s.reserve(measureJson(d)))return "ERR reply memory";serializeJson(d,s);return s;
}
String applySettings(JsonObjectConst v) {

  Config next=config;
  for(JsonPairConst kv:v) {
    String name=kv.key().c_str();JsonVariantConst value=kv.value();
    if(name=="radio_prev"||name=="radio_trial")continue; // read-only (configJson): radio previous / radio try
    else if(name=="key") {if(!value.is<const char*>()||!next.setKey(value.as<String>()))return "ERR key must be 64 hexadecimal digits";}
    else if(name=="name") {if(!value.is<const char*>() || value.as<String>().length()>24 || value.as<String>().length()<1)return "ERR name: 1..24 UTF-8 bytes";strlcpy(next.name,value.as<const char*>(),sizeof(next.name));}
    else if(name=="frequency" || name=="bandwidth") {
      if(!value.is<float>() && !value.is<int>())return "ERR numeric value required";
      if(name=="frequency")next.frequency=value.as<float>();else next.bandwidth=value.as<float>();
    } else if(name=="sf"||name=="cr"||name=="power"||name=="hops"||name=="path_hash"||name=="brightness") {
      if(!value.is<int>())return "ERR integer value required";int n=value.as<int>();
      if(name=="sf") {if(n<MM_MIN_SF||n>12)return "ERR SF " MM_TEXT(MM_MIN_SF) "..12";next.sf=n;}
      if(name=="cr") {if(n<5||n>8)return "ERR CR 5..8";next.cr=n;}
      if(name=="power") {if(n<0||n>MM_MAX_POWER)return "ERR power 0.." + String(MM_MAX_POWER) + " dBm";next.power=n;}
      if(name=="hops") {if(n<0||n>7)return "ERR hops 0..7";next.hops=n;}
      if(name=="path_hash") {if(n<1||n>3)return "ERR path_hash 1..3 bytes";next.pathHash=n;}
      if(name=="brightness") {if(n<10||n>255)return "ERR brightness 10..255";next.brightness=n;}
    } else if(name=="notify_led"||name=="notify_wake"||name=="notify_popup") {
      if(!value.is<int>()||value.as<int>()<0||value.as<int>()>2)return "ERR notification mode 0 off, 1 all, 2 mentions";
      if(name=="notify_led")next.notifyLed=value.as<int>();if(name=="notify_wake")next.notifyWake=value.as<int>();if(name=="notify_popup")next.notifyPopup=value.as<int>();
    } else if(name=="notify_words") {
      if(!value.is<const char*>()||value.as<String>().length()>96)return "ERR notify_words: up to 96 UTF-8 bytes";strlcpy(next.notifyWords,value.as<const char*>(),sizeof next.notifyWords);
    } else if(name=="utc_offset") {
      if(!value.is<int>())return "ERR integer UTC offset required";int n=value.as<int>();if(n<-720||n>840||n%15)return "ERR UTC offset minutes: -720..840, step 15";next.utcOffset=n;
    } else if(name=="auto_lock"||name=="dim_after") {
      if(!value.is<int>())return "ERR integer value required";int n=value.as<int>();
      if(n!=0 && (n<(name=="auto_lock"?30:10)||n>600))return "ERR timeout 0 or 30..600 (dim: 10..600)";
      if(name=="auto_lock")next.autoLock=n;else next.dimAfter=n;
    } else if(name=="apps") {
      AppMenu menu;
      if(!value.is<const char*>()||!appsParse(value.as<const char*>(),menu,true)){String all;for(uint8_t i=0;i<uiAppCount;i++)all+=String(i?" ":"")+uiApps[i];return "ERR apps: IDs separated by spaces, -ID hides, {NAME ID ...} is a folder (up to 6): "+all;}
      String text=appsText(value.as<const char*>());if(text.length()>=sizeof next.apps)return "ERR apps: too long";strlcpy(next.apps,text.c_str(),sizeof next.apps);
    } else if(name=="region") { // "" or "*": none; the same name keeps its key (an app may have set a private one)
      if(!value.is<const char*>())return "ERR region: text";String raw=value.as<String>();raw.trim();
      if(!raw.length()||raw==regions::Unscoped){next.region[0]=0;memset(next.regionKey,0,16);}
      else if(raw!=config.region){String r=regions::normalize(raw);if(!r.length())return "ERR region: letters, digits and '-', up to 30 bytes";strlcpy(next.region,r.c_str(),sizeof next.region);regions::keyOf(r,next.regionKey);}
    } else if(name=="lang") {
      int l=value.is<const char*>()?langFromCode(value.as<String>()):-1;
      if(l<0||!langAvailable(l)){String all;for(int i=0;i<LangCount;i++)if(langAvailable(i))all+=String(all.length()?"|":"")+langCodes[i];return "ERR lang: "+all;}next.lang=l;
    } else if(name=="relay"||name=="gps"||name=="sound"||name=="russian"||name=="battery_volts"||name=="lock_details"||name=="notify_failed"||name=="net_auto"||name=="channel_retry"||name=="double_back"||name=="flip"||name=="rx_boost"||name=="lna") {
      if(!value.is<bool>())return "ERR boolean required";bool n=value.as<bool>();if(name=="net_auto")next.netAuto=n;if(name=="flip")next.flip=n;if(name=="channel_retry")next.channelRetry=n;if(name=="double_back")next.doubleBack=n;
      if(name=="rx_boost"){if(!radioRxBoostAdjustable())return "ERR rx_boost: not on this board";next.rxBoost=n;}if(name=="lna"){if(!radioLnaAdjustable())return "ERR lna: the front end of this board has no switchable LNA";next.lna=n;}
      if(name=="notify_failed")next.notifyFailed=n;if(name=="relay")next.relay=n;if(name=="gps")next.gps=n;if(name=="sound")next.sound=n;if(name=="battery_volts")next.batteryVolts=n;if(name=="lock_details")next.lockDetails=n;
      if(name=="russian"&&!v.containsKey("lang")&&(n||next.lang==LangRu))next.lang=n?LangRu:LangEn; // pages from before "lang": false leaves other languages alone
    } else return "ERR unknown setting: "+name;
  }
  if(!next.valid())return "ERR invalid settings; the bands are 863..870 and 902..928 MHz";
  if(!next.sameRadio(config.radio())){
    if(radioWrite==WriteTry){if(!config.trial.set())next.trial=config.radio();if(next.sameRadio(next.trial))next.trial=RadioProfile();}
    else if(radioWrite==WriteRevert)next.trial=RadioProfile();
    else if(config.trial.set()){next.previous=config.trial;next.trial=RadioProfile();} // a change during a test: the saved one was the last
    else next.previous=config.radio();
  }
  Config old=config;config=next;
  bool radioChanged=old.frequency!=config.frequency||old.bandwidth!=config.bandwidth||old.sf!=config.sf||old.cr!=config.cr||old.power!=config.power||old.hops!=config.hops||old.pathHash!=config.pathHash||old.relay!=config.relay||old.rxBoost!=config.rxBoost||old.lna!=config.lna||memcmp(old.key,config.key,sizeof old.key)||memcmp(old.regionKey,config.regionKey,sizeof old.regionKey);
  if(radioChanged&&meshRadio.busy()){config=old;return "ERR radio busy; retry";}
  if(radioChanged&&!meshRadio.applyConfig()) {config=old;meshRadio.applyConfig();return "ERR radio rejected settings; restored previous";}
  if(!config.save()){config=old;if(radioChanged)meshRadio.applyConfig();return "ERR settings storage; restored previous";}
  meshServer.configChanged();if(strcmp(old.name,config.name))bleRename();if(old.brightness!=config.brightness)hardware.brightness(uiScreenOff()?0:config.brightness);
#if defined(MM_FLIP)
  if(old.flip!=config.flip)hardware.flip();
#endif
  if(old.gps!=config.gps)hardware.setGps(config.gps);
  meshRadio.event="Settings saved";meshRadio.dirty=true;return "OK settings saved";
}
// Radio profiles of the networks catalogue: "radio try {frequency,bandwidth,sf,cr}" applies one for a test (not saved:
// a restart returns the saved one), "radio keep" saves the test, "radio revert" ends it, "radio previous" goes back to
// the profile before the last change (and keeps the current one as the previous).
String radioCommand(const String& line){
  const Config& c=config;String reply;const char* usage="ERR radio try {frequency,bandwidth,sf,cr}|keep|revert|previous";
  if(line.startsWith("radio try ")){
    StaticJsonDocument<192>d;if(deserializeJson(d,line.substring(10))||!d.is<JsonObject>()||d.size()!=4)return usage;
    for(const char* k:{"frequency","bandwidth","sf","cr"})if(!d.containsKey(k))return usage;
    radioWrite=WriteTry;reply=applySettings(d.as<JsonObjectConst>());radioWrite=WriteNormal;
    return reply.startsWith("OK")?(c.trial.set()?"OK radio test":"OK radio saved settings"):reply;
  }
  if(line=="radio keep"){if(!c.trial.set())return "ERR radio: no test";RadioProfile saved=c.trial;config.previous=saved;config.trial=RadioProfile();
    if(!config.save()){config.trial=saved;return "ERR settings storage";}meshRadio.dirty=true;return "OK radio test saved";}
  bool test=c.trial.set(),back=line=="radio revert";
  if(!back&&line!="radio previous")return usage;
  if(back!=test)return test?"ERR radio: test running":"ERR radio: no test";
  if(!test&&!c.previous.set())return "ERR radio: no previous settings";
  StaticJsonDocument<192>j;profileJson(j.to<JsonObject>(),test?c.trial:c.previous);
  radioWrite=test?WriteRevert:WriteNormal;reply=applySettings(j.as<JsonObjectConst>());radioWrite=WriteNormal;
  return reply.startsWith("OK")?"OK radio restored":reply;
}
namespace {uint32_t restartAt=0;}
const char* roleName(uint8_t role){return role==RoleRepeater?"repeater":role==RoleRoom?"room":"normal";}
String setRole(uint8_t role){
  if(role>=RoleCount)return "ERR role normal|repeater|room";if(role==config.role)return String("OK role ")+roleName(role)+" already running";
  if(!config.saveRole(role))return "ERR role not saved";restartAt=millis()+1500;return String("OK role ")+roleName(role)+"; restarting";
}
void restartTick(){if(restartAt&&int32_t(millis()-restartAt)>=0){meshRadio.flush();ESP.restart();}} // contacts saved a moment later are written first
String executeCommand(const String& input) {
  String line=input;line.trim();
  if(line.startsWith("map "))return maps.command(line);
#if !defined(MM_NO_WIFI)
  if(line=="internet"||line.startsWith("internet "))return internet.command(line);
#endif
  if(line=="chess"||line.startsWith("chess "))return chessNet.command(line);
  if(line=="pet"||line.startsWith("pet "))return creature.command(line);
  if(line=="dice"||line.startsWith("dice "))return dicer.command(line);
  if(line=="duel"||line.startsWith("duel "))return duels.command(line);
  if(line=="tour"||line.startsWith("tour "))return tour::net.command(line);
  if(line=="ui")return uiStatus();
  if(line=="navigation")return navigation.info();
  if(line=="radar")return radar.json();
  if(line=="radar web"||line.startsWith("radar do "))return webRadarCommand(line);
  if(line=="connections")return connectionCredentials(); // Wi-Fi password and BLE PIN: USB or a paired BLE client
  if(line=="calibrate start"){if(!hardware.compassOk)return "ERR compass unavailable";navigation.start();return "OK rotate device in all directions for at least 20 seconds";}
  if(line=="calibrate finish")return navigation.finish()?"OK compass calibration saved":"ERR calibration needs 20 samples and wider rotation";
  if(line=="clock")return hardware.clockInfo();
  if(line.startsWith("clock ")){StaticJsonDocument<128>d;if(deserializeJson(d,line.substring(6))||!d["unix"].is<uint32_t>())return "ERR clock JSON unix seconds";return hardware.setUtc(d["unix"],d["source"]=="phone"?"phone":"manual",true)?"OK UTC clock synchronized":"ERR clock range 2025..2038";}
  if(line=="status")return statusJson();
  if(line=="role")return String("{\"role\":\"")+roleName(config.role)+"\",\"roles\":[\"normal\",\"repeater\",\"room\"]}";
  if(line.startsWith("role ")){String r=line.substring(5);return setRole(r=="normal"?RoleNormal:r=="repeater"?RoleRepeater:r=="room"?RoleRoom:RoleCount);}
  // Repeater or room server: status (no passwords), its passwords, its MeshCore CLI as the local admin, a room post.
  if(line=="server")return meshServer.json();
  if(line=="server secrets")return meshServer.json(true);
  if(line.startsWith("server cli ")){if(!meshServer.running())return "ERR server role is not running";int at=input.indexOf("server cli ");return meshServer.command(input.substring(at+11));} // untrimmed: "set guest.password " clears it
  if(line.startsWith("server post ")){if(!meshServer.room())return "ERR room server role is not running";return meshServer.post(line.substring(12))?"OK post stored":"ERR post: 1-151 UTF-8 bytes";}
  if(line=="config")return configJson();
  if(line.startsWith("radio "))return radioCommand(line);
  if(line=="key")return configJson(true); // explicitly requested; never put in ordinary diagnostics
  // Backup (docs/backup.md): the node key (USB, a paired BLE client, the access point: Portal.cpp) and a contact of a backup.
  if(line=="identity"){String k=meshRadio.privateKeyText();return k.length()?"{\"private_key\":\""+k+"\",\"public_key\":\""+meshRadio.publicKeyText()+"\"}":"ERR identity unavailable";}
  if(line.startsWith("identity set ")){int r=meshRadio.restoreKey(line.substring(13));if(r==1)restartAt=millis()+1500;
    return r==1?"OK identity saved; restarting":r==0?"OK identity unchanged":r==-1?"ERR identity: 128 hexadecimal digits of a MeshCore private key":"ERR identity storage";}
  if(line.startsWith("contact add ")){StaticJsonDocument<384>d;uint8_t key[32];const char* k=nullptr;bool ok=!deserializeJson(d,line.substring(12))&&(k=d["key"])&&strlen(k)==64;for(int i=0;ok&&i<64;i++)ok=isxdigit((unsigned char)k[i]);
    if(!ok||!mesh::Utils::fromHex(key,32,k))return "ERR contact add {key,name[,type,lat,lon]}";
    return meshRadio.learnContact(key,d["name"]|"",d["type"]|1,lroundf((d["lat"]|0.0f)*1e6f),lroundf((d["lon"]|0.0f)*1e6f))?"OK contact saved":"ERR contact: the normal mode, type 1..4";}
  if(line=="wardrive")return wardrive::json();
  if(line.startsWith("wardrive do ")){StaticJsonDocument<512>d;if(deserializeJson(d,line.substring(12))||!d.is<JsonObject>())return "ERR wardrive do {JSON}";return wardrive::command(d.as<JsonObjectConst>());}
  if(line.startsWith("wardrive log "))return wardrive::log(line.substring(13));
  if(line=="people")return people::json();
  if(line.startsWith("people do ")){StaticJsonDocument<256>d;if(deserializeJson(d,line.substring(10))||!d.is<JsonObject>())return "ERR people JSON";return people::command(d.as<JsonObjectConst>());}
  if(line=="quick")return quickSend::json();
  if(line.startsWith("quick do ")){StaticJsonDocument<512>d;if(deserializeJson(d,line.substring(9))||!d.is<JsonObject>())return "ERR quick do {JSON}";return quickSend::command(d.as<JsonObjectConst>());}
  if(line=="messages")return messagesJson();
  if(line=="nodes")return nodesJson();
  if(line=="channels")return channelsJson(true); // USB and a paired BLE client: the private links too
  if(line=="regions")return regions::json();
  // Network search (NetFind.h): "netfind start" - the places near the position (all profiles without one), "all" - every
  // profile, "LAT LON" - near that position (the page and the app: the phone's or browser's); "use N" tests result N.
  if(line=="netfind")return netfind::json();
  if(line=="netfind stop"){netfind::stop();return "OK network search stopped";}
  if(line.startsWith("netfind use "))return netfind::use(line.substring(12).toInt());
  if(line=="netfind start"||line.startsWith("netfind start ")){
    if(config.role!=RoleNormal)return "ERR mode: the network search needs the normal mode";
    String a=line.substring(13);a.trim();float lat=0,lon=0;int space=a.indexOf(' ');bool at=space>0;
    if(at){lat=a.substring(0,space).toFloat();lon=a.substring(space+1).toFloat();if(fabsf(lat)>90||fabsf(lon)>180||(!lat&&!lon))return "ERR netfind start [all|LAT LON]";}
    else if(a.length()&&a!="all")return "ERR netfind start [all|LAT LON]";
    return netfind::start(a=="all",at?&lat:nullptr,at?&lon:nullptr)?"OK network search started":meshRadio.busy()||regions::searching()?"ERR radio busy; retry":"ERR radio offline";
  }
  if(line=="regions find")return config.role!=RoleNormal?"ERR mode: the region search needs the normal mode":regions::find()?"OK region search started":"ERR radio offline";
  if(line.startsWith("channel do ")){StaticJsonDocument<512>d;if(deserializeJson(d,line.substring(11))||!d.is<JsonObject>())return "ERR channel do {JSON}";return channelCommand(d.as<JsonObjectConst>());}
  if(line=="hello")return meshRadio.sendHello()?"OK hello queued":"ERR hello failed";
  if(line=="position")return meshRadio.sendPosition()?"OK position queued":"ERR position needs GPS fix";
  if(line=="txframe")return meshRadio.diagnosticFrame();
  if(line.startsWith("ingest ")) {
    String hex=line.substring(7);if(hex.length()%2 || hex.length()>meshmesh::MaxPacket*2)return "ERR frame size";
    uint8_t bytes[meshmesh::MaxPacket];
    for(unsigned i=0;i<hex.length()/2;i++) {String part=hex.substring(i*2,i*2+2);char* end;unsigned long v=strtoul(part.c_str(),&end,16);if(*end || !isxdigit(part[0]) || !isxdigit(part[1]))return "ERR hex";bytes[i]=v;}
    return meshRadio.diagnosticIngest(bytes,hex.length()/2)?"OK diagnostic frame accepted (USB, not RF)":"ERR diagnostic frame rejected";
  }
  if(line=="recalibrate")return meshRadio.recalibrate()?"OK radio set up again":"ERR radio busy with a packet";
  if(line=="selftest")return meshRadio.selfTest()?"OK crypto/UTF-8/tamper selftest":"ERR selftest";
  if(line=="wifi") {portalToggle();return portalActive()?"OK Wi-Fi portal on; credentials on device":"OK Wi-Fi off";}
  if(line=="remote"||line.startsWith("remote "))return remote::usbCommand(line);
  if(line=="ble") {bleToggle();return bleActive()?"OK BLE on":"OK BLE off";}
  if(line=="restart"){restartAt=millis()+1000;return "OK restarting";}
  if(line=="poweroff")return powerOff(); // e.g. after fsformat: the settings are read at boot
#if !defined(MM_NRF52)
  if(line=="flashstatus")return flashInfo();
  if(line=="flashprobe"){if(meshRadio.busy())return "ERR radio busy";return flashProbe(hardware.fsOk);}
#endif
  if(line=="fsformat") {
    if(hardware.fsOk)return "ERR filesystem already mounted; no format";
    if(meshRadio.busy())return "ERR radio busy";
#if defined(MM_NRF52)
    hardware.fsOk=LittleFS.format() && LittleFS.begin(false,"/littlefs",10,"littlefs");
    return hardware.fsOk?"OK MeshMesh filesystem initialized":"ERR filesystem";
#else
    String reply=formatStorage();hardware.fsOk=reply.startsWith("OK");return reply;
#endif
  }
  if(line.startsWith("resetpath ")||line.startsWith("forget ")) { // node card actions, as on the M9 screen
    bool reset=line.startsWith("resetpath ");String hex=line.substring(reset?10:7);char* end=nullptr;uint64_t id=strtoull(hex.c_str(),&end,16);
    if(!id||!end||*end||hex.length()>16)return "ERR node ID";
    if(reset)return meshRadio.resetPath(id)?"OK path reset; next message floods":"ERR path reset failed";
    return meshRadio.removeContact(id)?"OK contact removed; its next advert adds it again":"ERR contact not removed";
  }
  // The app over USB or BLE: text with line breaks, which a command line cannot carry.
  if(line.startsWith("sendjson ")){StaticJsonDocument<1024>d;if(deserializeJson(d,line.substring(9))||!d["to"].is<const char*>()||!d["text"].is<const char*>())return "ERR sendjson {\"to\":\"ALL|NODE_ID\",\"text\":\"...\"}";return executeCommand("send "+d["to"].as<String>()+" "+d["text"].as<String>());}
  if(line.startsWith("send ")) {
    int at=line.indexOf(' ',5);if(at<0)return "ERR send ALL|NODE_ID text";
    String to=line.substring(5,at);uint64_t id=meshmesh::Broadcast;
    if(to!="ALL") {char* end=nullptr;id=strtoull(to.c_str(),&end,16);if(!id || !end || *end || to.length()>16)return "ERR node ID";}
    return meshRadio.sendMessage(line.substring(at+1),id)?"OK message queued":"ERR message rejected";
  }
  if(line.startsWith("resend ")){ // a message of the history once more: SESSION ID as in "messages"
    char* end=nullptr;uint32_t session=strtoul(line.c_str()+7,&end,10),id=strtoul(end,&end,10);const ChatMessage* m=*end?nullptr:meshRadio.find(id,session);
    if(!m)return "ERR resend SESSION ID: no such message";if(!meshRadio.canResend(*m))return "ERR resend: only an undelivered message";
    return meshRadio.resend(*m)?"OK message queued":"ERR message rejected";
  }
  if(line.startsWith("set autoadd ")){
    const char* value=line.c_str()+12;char* end;
    unsigned long mask=strtoul(value,&end,0);
    if(end==value||*end||mask>31)return "ERR autoadd 0..31";
    return meshRadio.setAutoAdd(mask,meshRadio.autoAddHops)?"OK autoadd":"ERR autoadd";
  }
  if(line.startsWith("set ")) {
    DynamicJsonDocument d(2048);if(deserializeJson(d,line.substring(4)) || !d.is<JsonObject>())return "ERR set {JSON object}";
    return applySettings(d.as<JsonObjectConst>());
  }
  return "Commands: status, role, role normal|repeater|room, server, server secrets, server cli TEXT, server post TEXT, config, key, identity, identity set HEX, contact add {JSON}, set autoadd MASK, connections, messages, quick, quick do {JSON}, people, people do {JSON}, wardrive, wardrive do {JSON}, wardrive log mesh|nets FROM, radar, radar web, radar do {JSON}, set {JSON}, radio try {JSON}|keep|revert|previous, send ALL|NODE_ID|CHANNEL_ID text, sendjson {JSON}, channels, channel do {JSON}, regions, regions find, netfind, netfind start [all|LAT LON]|stop|use N, chess, duel, duel invite NODE_ID checkers|sea, pet, pet adopt|release|cuddle|feed|heal|mortal on|off|name NAME|skip SECONDS, hello, position, resetpath NODE_ID, forget NODE_ID, selftest, wifi, internet, ble, remote, remote login|status|cli|trace NODE_ID [text], recalibrate, fsformat, restart, poweroff";
}
