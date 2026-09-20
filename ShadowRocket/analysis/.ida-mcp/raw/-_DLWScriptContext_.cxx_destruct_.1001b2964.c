// -[DLWScriptContext .cxx_destruct] @ 0x1001b2964
void __cdecl -[DLWScriptContext .cxx_destruct](DLWScriptContext *self, SEL a2)
{
  objc_storeStrong((id *)&self->_operationQueue, 0);
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong((id *)&self->_proxySession, 0);
  objc_storeStrong((id *)&self->_session, 0);
  objc_storeStrong((id *)&self->_bearerToken, 0);
}
