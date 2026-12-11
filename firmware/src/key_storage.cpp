#include "key_storage.h"
#include <Arduino.h>
#include <SD_MMC.h>
#include <LittleFS.h>
#include <FS.h>
#include <string.h>
#include <stdio.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

namespace {
static bool storage_available = false;
static bool using_sd_storage = false;
static FS* active_fs = nullptr;
static SemaphoreHandle_t storage_mutex = nullptr;
static key_storage_entry_t scratch[KEY_STORAGE_MAX_KEYS];
static constexpr int SD_CLK=38, SD_CMD=40, SD_D0=39, SD_D1=41, SD_D2=48, SD_D3=47;
static bool lock_storage() {
    return storage_mutex && xSemaphoreTake(storage_mutex,pdMS_TO_TICKS(5000))==pdTRUE;
}
static void unlock_storage() { if(storage_mutex) xSemaphoreGive(storage_mutex); }
static int hex_value(char c) {
    if(c>='0'&&c<='9') return c-'0';
    if(c>='A'&&c<='F') return c-'A'+10;
    if(c>='a'&&c<='f') return c-'a'+10;
    return -1;
}
static bool parse_u32(const String& s,uint32_t* out) {
    if(!out||s.length()==0) return false;
    uint64_t n=0;
    for(size_t i=0;i<s.length();++i) {
        char c=s[i]; if(c<'0'||c>'9') return false;
        n=n*10U+static_cast<uint32_t>(c-'0'); if(n>UINT32_MAX) return false;
    }
    *out=static_cast<uint32_t>(n); return true;
}
static bool protocol_length(key_protocol_t protocol,uint8_t* len) {
    if(!len) return false;
    if(protocol==PROTOCOL_DS1990A||protocol==PROTOCOL_CYFRAL) {*len=8;return true;}
    if(protocol==PROTOCOL_METAKOM) {*len=4;return true;}
    return false;
}
static bool decode_hex(const String& hex,uint8_t len,uint8_t* out) {
    if(!out||len==0||len>IBUTTON_ID_MAX_BYTES||hex.length()!=len*2) return false;
    for(uint8_t i=0;i<len;++i) {
        int hi=hex_value(hex[i*2]),lo=hex_value(hex[i*2+1]);
        if(hi<0||lo<0) return false;
        out[i]=static_cast<uint8_t>((hi<<4)|lo);
    }
    return true;
}
static void bytes_to_hex(const uint8_t* id,uint8_t len,char* out) {
    char* p=out;
    for(uint8_t i=0;i<len;++i){snprintf(p,3,"%02X",id[i]);p+=2;}
    *p='\0';
}
static bool write_header(File& f) {
    static const char header[]="index;name;protocol;id_hex;id_length;timestamp\n";
    return f.write(reinterpret_cast<const uint8_t*>(header),sizeof(header)-1)==sizeof(header)-1;
}
static bool write_entry(File& f,const key_storage_entry_t& e) {
    char id[IBUTTON_ID_MAX_BYTES*2+1]={0};bytes_to_hex(e.id,e.id_length,id);
    char row[KEY_STORAGE_MAX_NAME+96];
    int n=snprintf(row,sizeof(row),"%lu;%s;%d;%s;%u;%lu\n",
      static_cast<unsigned long>(e.index),e.name,static_cast<int>(e.protocol),id,
      static_cast<unsigned>(e.id_length),static_cast<unsigned long>(e.timestamp));
    return n>0&&static_cast<size_t>(n)<sizeof(row)&&
      f.write(reinterpret_cast<const uint8_t*>(row),static_cast<size_t>(n))==static_cast<size_t>(n);
}
static int load_unlocked(key_storage_entry_t* entries,int max_entries) {
    if(!storage_available||!active_fs||!entries||max_entries<=0) return 0;
    if(max_entries>KEY_STORAGE_MAX_KEYS) max_entries=KEY_STORAGE_MAX_KEYS;
    File f=active_fs->open(KEY_STORAGE_FILE,FILE_READ); if(!f) return 0;
    int count=0; bool first=true;
    while(f.available()&&count<max_entries) {
        String line=f.readStringUntil('\n');line.trim();if(line.length()==0)continue;
        if(first){first=false;if(line.startsWith("index;"))continue;}
        int p1=line.indexOf(';');if(p1<=0)continue;
        int p2=line.indexOf(';',p1+1),p3=line.indexOf(';',p2+1),
            p4=line.indexOf(';',p3+1),p5=line.indexOf(';',p4+1);
        if(p2<=p1+1||p3<=p2+1||p4<=p3+1||p5<=p4+1)continue;
        String idxs=line.substring(0,p1),name=line.substring(p1+1,p2),
          protos=line.substring(p2+1,p3),idhex=line.substring(p3+1,p4),
          lens=line.substring(p4+1,p5),times=line.substring(p5+1);
        uint32_t index=0,protocol=0,len=0,timestamp=0;
        if(!parse_u32(idxs,&index)||!parse_u32(protos,&protocol)||
           !parse_u32(lens,&len)||!parse_u32(times,&timestamp))continue;
        if(name.length()==0||name.length()>=KEY_STORAGE_MAX_NAME||
           protocol<PROTOCOL_DS1990A||protocol>PROTOCOL_METAKOM||
           len==0||len>IBUTTON_ID_MAX_BYTES)continue;
        key_storage_entry_t e={};
        e.index=index; e.protocol=static_cast<key_protocol_t>(protocol);
        e.id_length=static_cast<uint8_t>(len);e.timestamp=timestamp;
        uint8_t expected=0;
        if(!protocol_length(e.protocol,&expected)||expected!=e.id_length||
           !decode_hex(idhex,e.id_length,e.id))continue;
        memcpy(e.name,name.c_str(),name.length());e.name[name.length()]='\0';
        entries[count++]=e;
    }
    f.close();return count;
}
static uint32_t next_unlocked() {
    int count=load_unlocked(scratch,KEY_STORAGE_MAX_KEYS);uint32_t next=1;
    for(int i=0;i<count;++i) if(scratch[i].index>=next) {
        if(scratch[i].index==UINT32_MAX)return UINT32_MAX;
        next=scratch[i].index+1;
    }
    return next;
}
}

bool key_storage_init() {
    if(!storage_mutex) storage_mutex=xSemaphoreCreateMutex();
    if(!storage_mutex||!lock_storage()) return false;
    storage_available=false; using_sd_storage=false; active_fs=nullptr;
    // Prefer removable SD storage when a card is present.
    const bool pins_ok=SD_MMC.setPins(SD_CLK,SD_CMD,SD_D0,SD_D1,SD_D2,SD_D3);
    if(pins_ok && SD_MMC.begin("/sdcard",false,false,20000000,5) && SD_MMC.cardType()!=CARD_NONE) {
        active_fs=&SD_MMC; using_sd_storage=true;
        Serial.printf("Storage backend: microSD, size: %llu MB\\n", SD_MMC.cardSize()/(1024ULL*1024ULL));
    } else {
        SD_MMC.end();
        Serial.println("microSD unavailable; trying internal flash (LittleFS)");
        // Format the dedicated internal partition on first use if it is blank or invalid.
        if(LittleFS.begin(true,"/littlefs",10,"storage")) {
            active_fs=&LittleFS;
            Serial.printf("Storage backend: internal flash LittleFS, total=%u, used=%u bytes\\n", (unsigned)LittleFS.totalBytes(), (unsigned)LittleFS.usedBytes());
        }
    }
    if(!active_fs) { Serial.println("No persistent key storage available"); unlock_storage(); return false; }
    storage_available=true;
    if(!active_fs->exists(KEY_STORAGE_FILE) && active_fs->exists(KEY_STORAGE_BACKUP_FILE)) {
        if(!active_fs->rename(KEY_STORAGE_BACKUP_FILE,KEY_STORAGE_FILE)) { storage_available=false; active_fs=nullptr; unlock_storage(); return false; }
    }
    active_fs->remove(KEY_STORAGE_TEMP_FILE);
    if(!active_fs->exists(KEY_STORAGE_FILE)) {
        File file=active_fs->open(KEY_STORAGE_FILE,FILE_WRITE);
        if(!file || !write_header(file)) { if(file) file.close(); storage_available=false; active_fs=nullptr; unlock_storage(); return false; }
        file.close();
    }
    unlock_storage(); return true;
}
bool key_storage_available(){return storage_available;}
const char* key_storage_backend(){return !storage_available ? "unavailable" : (using_sd_storage ? "microSD" : "internal-flash");}
bool key_storage_save(const char* name,key_protocol_t protocol,const uint8_t* id,
                      uint8_t id_length,uint32_t* saved_index) {
    uint8_t expected=0;
    if(!storage_available||!active_fs||!name||!id||name[0]=='\0'||strlen(name)>=KEY_STORAGE_MAX_NAME||
       strchr(name,';')||strchr(name,'\n')||strchr(name,'\r')||strchr(name,'"')||
       strchr(name,'\\')||!protocol_length(protocol,&expected)||id_length!=expected)return false;
    if(!lock_storage())return false;
    uint32_t index=next_unlocked();
    if(index==UINT32_MAX){unlock_storage();return false;}
    key_storage_entry_t e={};e.index=index;e.protocol=protocol;e.id_length=id_length;
    e.timestamp=millis()/1000U;memcpy(e.name,name,strlen(name)+1);memcpy(e.id,id,id_length);
    File f=active_fs->open(KEY_STORAGE_FILE,FILE_APPEND);
    if(!f){unlock_storage();return false;}
    bool ok=write_entry(f,e);f.flush();f.close();
    if(ok&&saved_index)*saved_index=index;
    unlock_storage();return ok;
}
int key_storage_load_all(key_storage_entry_t* entries,int max_entries) {
    if(!entries||max_entries<=0||!lock_storage())return 0;
    int n=load_unlocked(entries,max_entries);unlock_storage();return n;
}
bool key_storage_delete(uint32_t index) {
    if(!storage_available||!active_fs||!lock_storage())return false;
    if(!active_fs->exists(KEY_STORAGE_FILE) && active_fs->exists(KEY_STORAGE_BACKUP_FILE)) {
        bool restored=active_fs->rename(KEY_STORAGE_BACKUP_FILE,KEY_STORAGE_FILE);
        if(!restored) { unlock_storage(); return false; }
    }
    int count=load_unlocked(scratch,KEY_STORAGE_MAX_KEYS);bool found=false;
    for(int i=0;i<count;++i)if(scratch[i].index==index){found=true;break;}
    if(!found){unlock_storage();return false;}
    active_fs->remove(KEY_STORAGE_TEMP_FILE);
    File tmp=active_fs->open(KEY_STORAGE_TEMP_FILE,FILE_WRITE);
    if(!tmp||!write_header(tmp)){if(tmp)tmp.close();active_fs->remove(KEY_STORAGE_TEMP_FILE);unlock_storage();return false;}
    bool ok=true;
    for(int i=0;i<count;++i)if(scratch[i].index!=index&&!write_entry(tmp,scratch[i])){ok=false;break;}
    tmp.flush();tmp.close();
    if(!ok){active_fs->remove(KEY_STORAGE_TEMP_FILE);unlock_storage();return false;}
    active_fs->remove(KEY_STORAGE_BACKUP_FILE);
    bool had=active_fs->exists(KEY_STORAGE_FILE);
    if(had&&!active_fs->rename(KEY_STORAGE_FILE,KEY_STORAGE_BACKUP_FILE)){
        active_fs->remove(KEY_STORAGE_TEMP_FILE);unlock_storage();return false;
    }
    if(!active_fs->rename(KEY_STORAGE_TEMP_FILE,KEY_STORAGE_FILE)){
        if(had)active_fs->rename(KEY_STORAGE_BACKUP_FILE,KEY_STORAGE_FILE);
        active_fs->remove(KEY_STORAGE_TEMP_FILE);unlock_storage();return false;
    }
    if(had)active_fs->remove(KEY_STORAGE_BACKUP_FILE);
    unlock_storage();return true;
}
int key_storage_count() {
    if(!storage_available||!active_fs||!lock_storage())return 0;
    int n=load_unlocked(scratch,KEY_STORAGE_MAX_KEYS);unlock_storage();return n;
}
uint32_t key_storage_next_index() {
    if(!storage_available||!active_fs||!lock_storage())return 0;
    uint32_t n=next_unlocked();unlock_storage();return n;
}
