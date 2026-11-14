#include "../recovery/DriveRecovery/HttpBufferPolicy.h"
#include <assert.h>
#include <stdio.h>
#include <string>
int main(){
 using namespace HttpBufferPolicy;
 assert(transmitBytes(0)==0&&transmitBytes(MaxUrlBytes+1)==0);
 for(size_t n=1;n<=MaxUrlBytes;n++){size_t tx=transmitBytes(n);assert(tx>=MinTransmitBytes&&tx<=MaxTransmitBytes&&tx%256==0);assert(tx>n+15+768);}
 std::string path="/github-production-release-asset/12345/firmware.bin?";path+=std::string(2400,'x');
 std::string firstLine="GET "+path+" HTTP/1.1\r\n";
 char oldBuffer[512];int old=snprintf(oldBuffer,sizeof(oldBuffer),"%s",firstLine.c_str());assert(old>=(int)sizeof(oldBuffer));
 size_t tx=transmitBytes(path.size()+48);std::string current(tx,'\0');int result=snprintf(&current[0],current.size(),"%s",firstLine.c_str());assert(result==(int)firstLine.size()&&result<(int)current.size());
 assert(current.substr(0,result)==firstLine);
 puts("HTTP TX: reproduced 512-byte truncation of signed query; 8192 URL-length cases fit bounded TX with header margin; oversize rejected.");
}
