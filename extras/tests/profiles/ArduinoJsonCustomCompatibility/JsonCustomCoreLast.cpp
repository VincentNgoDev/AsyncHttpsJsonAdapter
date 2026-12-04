#include "JsonCustomConfig.h"
#include <ArduinoJson.h>
#include <AsyncHttpsServer.h>
bool jsonCustomCoreLastProbe() {
    JsonDocument document;
    JsonObject object = document.to<JsonObject>();
    object["ok"] = 1.5;
    return object["ok"].as<double>() == 1.5;
}
