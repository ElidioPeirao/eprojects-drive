#include <assert.h>
#include <stdio.h>
#include <string>
#include <sstream>
#include <iostream>
#include "../recovery/DriveRecovery/LatestPolicy.h"
#include "../recovery/DriveRecovery/ReleaseFilter.h"
int main(int argc,char**){using namespace LatestPolicy;
 if(argc>1){std::string raw((std::istreambuf_iterator<char>(std::cin)),{});std::istringstream stream(raw);ReleaseFilter::Budget budget;ArduinoJson::JsonDocument doc(&budget);assert(ReleaseFilter::parse(stream,doc,budget,true)==ReleaseFilter::Ok&&doc["manifest"].is<const char*>());assert(!doc["draft"].as<bool>()&&!doc["prerelease"].as<bool>());assert(decide(doc["tag_name"].as<const char*>(),doc["tag_name"].as<const char*>())==CheckComponents);std::string compact;ArduinoJson::serializeJson(doc,compact);printf("Live latest object filtered: input=%zu output=%zu parserPeak=%zu\n",raw.size(),compact.size(),budget.peak);return 0;}
 assert(decide("v3.1.8","3.1.7")==CheckComponents);assert(decide("v3.1.8","3.1.8")==CheckComponents);assert(decide("v3.1.8","3.1.9")==NoUpdate);assert(decide("v3.1.10","3.1.9")==CheckComponents);assert(decide("v3.2.0","3.10.0")==NoUpdate);assert(decide("v4.0.0","3.99.99")==CheckComponents);assert(decide("v3.1.8","")==CheckComponents);assert(decide("v2.1.0","3.1.8")==Invalid);assert(decide("3.1.8-rc1","3.1.7")==Invalid);
 assert(decide("v3.1.7","3.1.7","3.1.8")==NoUpdate);assert(decide("v3.1.8","3.1.7","3.1.8")==CheckComponents);assert(decide("v3.1.8","3.1.9","3.1.8")==NoUpdate);
 std::string input="{\"tag_name\":\"v3.1.8\",\"draft\":false,\"prerelease\":false,\"body\":\""+std::string(100000,'x')+"\",\"assets\":[{\"name\":\"drive-ota.json\",\"url\":\"https://api.github.com/repos/ElidioPeirao/eprojects-drive/releases/assets/123\"}]}";
 ReleaseFilter::Budget budget;{ArduinoJson::JsonDocument doc(&budget);std::istringstream stream(input);assert(ReleaseFilter::parse(stream,doc,budget,true)==ReleaseFilter::Ok&&doc.is<ArduinoJson::JsonObject>());assert(std::string(doc["tag_name"].as<const char*>())=="v3.1.8");assert(doc["manifest"].is<const char*>()&&doc["body"].isNull()&&doc["assets"].isNull());assert(budget.peak<=32768);}
 assert(budget.used==0);{ArduinoJson::JsonDocument doc(&budget);std::istringstream stream("[]");assert(ReleaseFilter::parse(stream,doc,budget,true)==ReleaseFilter::WrongRoot);}
 puts("Latest-only: numeric version order, no downgrade, equal version checks all components, unsupported/unknown versions, streamed latest-object schema and bounded memory passed.");}
