// -[DLWMuxSession setSessionId:] @ 0x1000bca70 size=0xc
void __cdecl -[DLWMuxSession setSessionId:](DLWMuxSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_sessionId, a3);
}