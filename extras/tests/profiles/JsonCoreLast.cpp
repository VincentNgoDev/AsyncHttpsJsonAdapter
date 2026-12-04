#include <ArduinoJson.h>
#include <AsyncHttpsServer.h>
bool jsonCoreLastProbe() {
    JsonDocument document;
    JsonObject object = document.to<JsonObject>();
    object["ok"] = true;
    return object["ok"].as<bool>();
}
