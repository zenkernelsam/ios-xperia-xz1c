// -[DLWProxyStream isPlainHTTPProxyRequest] @ 0x100198780
bool __cdecl -[DLWProxyStream isPlainHTTPProxyRequest](DLWProxyStream *self, SEL a2)
{
  return (-[DLWBaseStream flags](self, "flags") & 0x1800) != 0;
}
