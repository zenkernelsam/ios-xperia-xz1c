// -[DLWMuxConnection setSessionId:] @ 0x100019ad0 size=0xc
void __cdecl -[DLWMuxConnection setSessionId:](DLWMuxConnection *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_sessionId, a3);
}