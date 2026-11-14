#pragma once
#include <stddef.h>
namespace HttpBufferPolicy {
constexpr size_t MaxUrlBytes=8192,ReceiveBytes=2048,MinTransmitBytes=2048,MaxTransmitBytes=10240;
inline size_t transmitBytes(size_t urlBytes){if(!urlBytes||urlBytes>MaxUrlBytes)return 0;size_t required=((urlBytes+1024+255)/256)*256;return required<MinTransmitBytes?MinTransmitBytes:required<=MaxTransmitBytes?required:0;}
}
