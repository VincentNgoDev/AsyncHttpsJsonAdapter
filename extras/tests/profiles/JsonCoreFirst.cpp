#include <AsyncHttpsServer.h>
#include <ArduinoJson.h>
bool jsonCoreFirstProbe() {
    JsonDocument document;
    JsonObject object = document.to<JsonObject>();
    object["ok"] = true;
    return object["ok"].as<bool>();
}
