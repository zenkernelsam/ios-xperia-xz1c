// -[DLWScriptContext setSession:] @ 0x1001b2924 size=0xc
void __cdecl -[DLWScriptContext setSession:](DLWScriptContext *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_session, a3);
}