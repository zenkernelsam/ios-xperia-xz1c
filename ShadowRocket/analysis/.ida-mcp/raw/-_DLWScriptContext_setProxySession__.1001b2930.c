// -[DLWScriptContext setProxySession:] @ 0x1001b2930 size=0xc
void __cdecl -[DLWScriptContext setProxySession:](DLWScriptContext *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_proxySession, a3);
}