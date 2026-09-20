// -[GCDAsyncUdpSocket bindToPort:error:] @ 0x10022814c
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[GCDAsyncUdpSocket bindToPort:error:](GCDAsyncUdpSocket *self, SEL a2, unsigned __int16 a3, id *a4)
{
  return -[GCDAsyncUdpSocket bindToPort:interface:error:](self, "bindToPort:interface:error:", a3, 0, a4);
}
