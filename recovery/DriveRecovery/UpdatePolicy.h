#pragma once
#include <stdint.h>
#include <stddef.h>
namespace SdPolicy {
enum Phase:uint8_t {Idle=0, Downloaded=1, InstallingHmi=2, InstallingEsp=3, Complete=4, Downloading=5, InstallingMaintenance=6, MaintenanceWritten=7};
inline bool hashText(const char*s){if(!s)return false;size_t n=0;for(;s[n];++n)if(!((s[n]>='0'&&s[n]<='9')||(s[n]>='a'&&s[n]<='f')))return false;return n==64;}
inline bool assetName(const char*s){if(!s||!*s)return false;size_t n=0;for(;s[n];++n)if(!((s[n]>='a'&&s[n]<='z')||(s[n]>='A'&&s[n]<='Z')||(s[n]>='0'&&s[n]<='9')||s[n]=='.'||s[n]=='_'||s[n]=='-'))return false;return n<=96&&s[0]!='.';}
inline bool sizeAllowed(uint32_t firmware,uint32_t hmi){return firmware>=65536&&firmware<=0x1c0000&&hmi>=4096&&hmi<=16000000;}
inline bool canExit(Phase p){return p==Idle||p==Downloaded||p==Complete||p==5;}
inline bool knownPhase(uint8_t p){return p<=MaintenanceWritten;}
struct Plan {bool firmware;bool hmi;bool maintenance=false;};
inline Plan choose(bool firmwareHashMatches,bool uiKnown,uint32_t observedVersion,uint32_t observedSignature,uint32_t requiredVersion,uint32_t requiredSignature,bool knownUiHashDiffers){
 return {!firmwareHashMatches,!uiKnown||observedVersion!=requiredVersion||observedSignature!=requiredSignature||knownUiHashDiffers};
}
}
