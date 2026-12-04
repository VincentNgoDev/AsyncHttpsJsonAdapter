#include "JsonCustomConfig.h"
#include <AsyncHttpsServer.h>
#include <ArduinoJson.h>
#include <AsyncHttpsJsonAdapter.h>
extern bool jsonCustomCoreFirstProbe();
extern bool jsonCustomCoreLastProbe();
void setup() {
    volatile bool results[] = {jsonCustomCoreFirstProbe(), jsonCustomCoreLastProbe()};
    (void)results;
}
void loop() {}
