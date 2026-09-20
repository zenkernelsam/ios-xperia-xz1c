// -[DLWScriptJSCBridge .cxx_destruct] @ 0x1001033fc
void __cdecl -[DLWScriptJSCBridge .cxx_destruct](DLWScriptJSCBridge *self, SEL a2)
{
  objc_storeStrong((id *)&self->_httpAPI, 0);
  objc_storeStrong((id *)&self->_environment, 0);
  objc_storeStrong((id *)&self->_network, 0);
  objc_storeStrong((id *)&self->_httpClient, 0);
  objc_storeStrong(&self->_store, 0);
  objc_storeStrong((id *)&self->_scheduler, 0);
  objc_storeStrong((id *)&self->_rocket, 0);
  objc_storeStrong((id *)&self->_utils, 0);
  objc_storeStrong((id *)&self->_notification, 0);
  objc_storeStrong((id *)&self->_console, 0);
}
