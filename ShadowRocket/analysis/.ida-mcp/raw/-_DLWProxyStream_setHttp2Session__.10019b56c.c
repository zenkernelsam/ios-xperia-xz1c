// -[DLWProxyStream setHttp2Session:] @ 0x10019b56c size=0x14
void __cdecl -[DLWProxyStream setHttp2Session:](DLWProxyStream *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_http2Session, a3);
}