#include "JsonCustomConfig.h"
#include <AsyncHttpsServer.h>
#include <ArduinoJson.h>
bool jsonCustomCoreFirstProbe() {
    JsonDocument document;
    JsonObject object = document.to<JsonObject>();
    object["ok"] = 1.5;
    return object["ok"].as<double>() == 1.5;
}
