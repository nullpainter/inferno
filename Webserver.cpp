#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

#include "Webserver.h"
#include "StateManager.h"
#include "Storage.h"
#include "TeamsBot.h"

ESP8266WebServer Webserver::_server(LISTENING_PORT);

void Webserver::handleClient()
{
  _server.handleClient();
}

void Webserver::setup()
{
  _server.on("/", help);
  _server.on("/off", off);
  _server.on("/on", on);
  _server.on("/monitor", monitor);
  _server.on("/status", status);
  _server.on("/fire", fire);
  _server.on("/teams/webhook", teamsWebhook);
  _server.onNotFound(help);

  _server.begin();

  Serial.printf("HTTP server started on port %d\n", LISTENING_PORT);
}

void Webserver::status()
{
  File file;
  if (!Storage::readFile("/status.txt", file))
  {
    return;
  }

  // Get status text
  char buffer[64];
  switch (StateManager::getState())
  {
  case State::On:
    strcpy(buffer, "on");
    break;
  case State::Off:
    strcpy(buffer, "off");
    break;
  case State::Monitor:
    strcpy(buffer, "monitoring");
    break;
  }

  // Append free heap text
  long freeMemoryBytes = ESP.getFreeHeap();

  char memoryBuffer[255];
  sprintf(memoryBuffer, ", free heap: %dKB", (freeMemoryBytes / 1024));
  strcat(buffer, memoryBuffer);

  String response = file.readString();
  response.replace("{status}", buffer);

  // Send response
  _server.send(200, "text/plain", response);
}

void Webserver::help()
{
  writeResponse("/help.txt");
}

void Webserver::fire()
{
  writeResponse("/fire.txt");
}

void Webserver::off()
{
  if (!verifyPost())
  {
    help();
    return;
  }

  StateManager::setState(State::Off);
  status();
}

void Webserver::on()
{
  if (!verifyPost())
  {
    help();
    return;
  }

  StateManager::setState(State::On);
  status();
}

void Webserver::monitor()
{
  if (!verifyPost())
  {
    help();
    return;
  }

  StateManager::setState(State::Monitor);
  status();
}

bool Webserver::verifyPost()
{
  if (_server.method() == HTTP_POST)
  {
    return true;
  }

  _server.send(405, "text/plain", "Method not allowed; GET / for help.\n\n");
  return false;
}

void Webserver::teamsWebhook()
{
  if (_server.method() != HTTP_POST)
  {
    _server.send(405, "text/plain", "Method not allowed\n");
    return;
  }

  String body = _server.arg("plain");
  
  if (body.length() == 0)
  {
    _server.send(400, "text/plain", "Empty payload\n");
    return;
  }

  Serial.println("[Webserver] Received Teams webhook");
  TeamsBot::processWebhook(body.c_str());
  
  _server.send(200, "text/plain", "OK\n");
}

void Webserver::writeResponse(const char *path)
{
  File file;
  if (!Storage::readFile(path, file))
  {
    return;
  }

  String response = file.readString();
  _server.send(200, "text/plain", response);
}