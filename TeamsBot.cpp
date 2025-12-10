
#include <ESP8266WiFi.h>

#include "LedControl.h"
#include "StateManager.h"
#include "TeamsBot.h"
#include "Storage.h"

char TeamsBot::_botName[64];
char TeamsBot::_webhookUrl[512];

bool TeamsBot::_configured = false;

WiFiClientSecure TeamsBot::_wifiClient;

bool TeamsBot::commandReceived(const char *text, const char *command)
{
    // Create text to search for - Teams uses bot name mentions
    char buffer[512];
    snprintf(buffer, sizeof(buffer), "@%s %s", _botName, command);

    return strcasestr(text, buffer) ? true : false;
}

void TeamsBot::processPayload(const char *payload)
{
    // Parse the Teams message payload
    DynamicJsonDocument doc(2048);
    DeserializationError error = deserializeJson(doc, payload);

    if (error)
    {
        Serial.printf("Failed to parse Teams payload: %s\n", error.c_str());
        return;
    }

    // Extract message text from Teams webhook format
    const char *text = doc["text"];
    if (!text)
    {
        return;
    }

    Serial.printf("Teams message: %s\n", text);

    // Alert if an alerting indicator is present in the message and if Inferno's in a monitor state
    if (StateManager::getState() == State::Monitor &&
        (strstr(text, alertIndicator) || strstr(text, dataDogIndicator)))
    {
        LedControl::on();
        LedControl::fadeOut(UNHEALTHY_DURATION);
    }
    else if (commandReceived(text, "on"))
    {
        StateManager::setState(State::On);
        sendMessage("🔥 Flame is ON");
    }
    else if (commandReceived(text, "party"))
    {
        LedControl::setMode(FlameMode::Party);
        StateManager::setState(State::On);
        sendMessage("🎉 Party mode activated!");
    }
    else if (commandReceived(text, "reset"))
    {
        LedControl::setMode(FlameMode::Flame);
        StateManager::setState(State::Monitor);
        sendMessage("🔄 Reset to monitoring mode");
    }
    else if (commandReceived(text, "off"))
    {
        // An "off" command is expected either after Inferno is in "on" state,
        // or in "monitoring" state but the monitoring incident has passed.
        // We should therefore fade out, but reset the state to monitor.
        LedControl::fadeOut();
        StateManager::setState(State::Monitor, true);
        sendMessage("✅ Flame is OFF, monitoring enabled");
    }
}

bool TeamsBot::sendMessage(const char *message)
{
    if (!_configured || strlen(_webhookUrl) == 0)
    {
        Serial.println(F("Teams webhook not configured"));
        return false;
    }

    // Avoid having to manage certificates
    _wifiClient.setInsecure();

    HTTPClient http;
    http.begin(_wifiClient, _webhookUrl);
    http.addHeader(F("Content-Type"), F("application/json"));

    // Create Teams message card format
    StaticJsonDocument<256> doc;
    doc["text"] = message;

    String payload;
    serializeJson(doc, payload);

    int httpCode = http.POST(payload);

    if (httpCode != HTTP_CODE_OK && httpCode != 200)
    {
        Serial.printf("Failed to send Teams message: %d\n", httpCode);
        http.end();
        return false;
    }

    http.end();
    return true;
}

bool TeamsBot::readConfig()
{
    // Incoming webhook URL
    File webhookFile;
    if (!Storage::readFile("secrets/teamsWebhook.txt", webhookFile))
    {
        Serial.println(F("Unable to read Teams webhook URL"));
        return false;
    }

    int bytes = webhookFile.readBytes(_webhookUrl, sizeof(_webhookUrl));
    _webhookUrl[bytes] = '\0';

    webhookFile.close();

    // Bot name
    File botNameFile;
    if (!Storage::readFile("secrets/teamsBotName.txt", botNameFile))
    {
        Serial.println(F("Unable to read Teams bot name"));
        return false;
    }

    bytes = botNameFile.readBytes(_botName, sizeof(_botName));
    _botName[bytes] = '\0';

    botNameFile.close();

    return true;
}

void TeamsBot::processWebhook(const char *payload)
{
    processPayload(payload);
}

void TeamsBot::update()
{
    // Load configuration on first call
    if (!_configured)
    {
        _configured = readConfig();
        if (_configured)
        {
            Serial.println(F("Teams bot configured"));
        }
    }

    // Teams bot primarily works via webhooks processed by the web server
    // This update method is kept for compatibility but doesn't need to poll
}
