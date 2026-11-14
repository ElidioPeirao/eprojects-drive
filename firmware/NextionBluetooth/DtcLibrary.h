#pragma once
#include <stdint.h>
#include "DtcDatabase.h"
#include "DtcCatalog.h"
namespace DtcLibrary {
enum State:uint8_t{Dormant,Loading,Ready,NoCard,NoFile,Invalid,ReadFailed};
void begin();void work();void retry();void unavailable();bool lookup(uint16_t code,bool english,DtcDb::Result&out);
unsigned scope();bool selectScope(unsigned value);State state();uint32_t revision();uint32_t contextRevision();uint32_t rows();
inline const char*scopeName(unsigned id){return id<DtcCatalog::ScopeCount?DtcCatalog::Scopes[id]:"GENERIC";}
}
