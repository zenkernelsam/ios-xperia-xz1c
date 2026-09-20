// -[DLWTcpStream setHttp2Session:] @ 0x100185d4c size=0x14
void __cdecl -[DLWTcpStream setHttp2Session:](DLWTcpStream *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_http2Session, a3);
}