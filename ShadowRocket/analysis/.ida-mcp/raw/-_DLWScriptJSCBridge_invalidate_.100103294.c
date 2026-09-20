// -[DLWScriptJSCBridge invalidate] @ 0x100103294
void __cdecl -[DLWScriptJSCBridge invalidate](DLWScriptJSCBridge *self, SEL a2)
{
  DLWScriptConsoleBridge *console; // x0
  DLWScriptNotificationBridge *notification; // x0
  DLWScriptUtilsBridge *utils; // x0
  DLWScriptRocket *rocket; // x0
  DLWScriptScheduler *scheduler; // x0
  id store; // x0
  DLWScriptRequest *httpClient; // x0
  DLWNetworkMessage *network; // x0
  DLWScriptEnvironment *environment; // x0
  DLWScriptHttpApiBridge *httpAPI; // x0

  -[DLWScriptScheduler removeAll](self->_scheduler, "removeAll");
  -[DLWScriptRequest invalidate](self->_httpClient, "invalidate");
  console = self->_console;
  self->_console = 0;
  objc_release(console);
  notification = self->_notification;
  self->_notification = 0;
  objc_release(notification);
  utils = self->_utils;
  self->_utils = 0;
  objc_release(utils);
  rocket = self->_rocket;
  self->_rocket = 0;
  objc_release(rocket);
  scheduler = self->_scheduler;
  self->_scheduler = 0;
  objc_release(scheduler);
  store = self->_store;
  self->_store = 0;
  objc_release(store);
  httpClient = self->_httpClient;
  self->_httpClient = 0;
  objc_release(httpClient);
  network = self->_network;
  self->_network = 0;
  objc_release(network);
  environment = self->_environment;
  self->_environment = 0;
  objc_release(environment);
  httpAPI = self->_httpAPI;
  self->_httpAPI = 0;
  objc_release(httpAPI);
}
