// -[DLWXHTTPSocket setSessionId:] @ 0x100035750 size=0xc
void __cdecl -[DLWXHTTPSocket setSessionId:](DLWXHTTPSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_sessionId, a3);
}