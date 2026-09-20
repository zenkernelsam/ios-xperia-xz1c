// -[DLWTcpStream isPlainHTTPProxyRequest] @ 0x10018561c
bool __cdecl -[DLWTcpStream isPlainHTTPProxyRequest](DLWTcpStream *self, SEL a2)
{
  return (-[DLWBaseStream flags](self, "flags") & 0x1000) != 0 || self->mitmSSLRef != 0;
}
