#ifndef _TEAMSBOT_H_
#define _TEAMSBOT_H_

#include <ESP8266HTTPClient.h>
#include <ArduinoJson.h>

// Duration to keep flame on after a monitoring alert (15 minutes)
#define UNHEALTHY_DURATION 900000

/**
 * @brief Microsoft Teams bot integration for Inferno
 * @remark Uses HTTP webhooks instead of WebSockets for ESP8266 compatibility
 */
class TeamsBot
{
public:
    static void update();

    /**
     * @brief Processes incoming webhook message from Teams
     * 
     * @param payload JSON payload from Teams webhook
     */
    static void processWebhook(const char *payload);

private:
    /**
     * @brief Sends a message to Teams channel via incoming webhook
     * 
     * @param message Message text to send
     * @return true if message sent successfully
     */
    static bool sendMessage(const char *message);

    /**
     * @brief Processes a Teams message
     *
     * @param payload JSON payload to process
     */
    static void processPayload(const char *payload);

    /**
     * @brief Reads Teams bot configuration from files in flash.
     *
     * @return whether files could be read
     */
    static bool readConfig();

    /**
     * @brief Identifies whether a @Inferno command has been received from a user.
     * @remark This matching is case-insensitive for Teams compatibility
     *
     * @param text Teams message text
     * @param command the command to test
     * @return true whether the payload matched the command.
     */
    static bool commandReceived(const char *text, const char *command);

    /**
     * @brief whether the TeamsBot configuration has been loaded
     */
    static bool _configured;

    static char _botName[64];
    static char _webhookUrl[512];

    static WiFiClientSecure _wifiClient;

    static const inline char *alertIndicator = "[Alerting]";
    static const inline char *dataDogIndicator = "Triggered: ";
};
#endif
