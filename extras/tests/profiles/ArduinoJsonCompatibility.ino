#include <AsyncHttpsServer.h>
#include <ArduinoJson.h>
#include <AsyncHttpsJsonAdapter.h>

extern bool jsonCoreFirstProbe();
extern bool jsonCoreLastProbe();

void setup() {
    volatile bool results[] = {jsonCoreFirstProbe(), jsonCoreLastProbe()};
    (void)results;
}

void loop() {}
