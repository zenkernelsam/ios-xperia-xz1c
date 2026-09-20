// -[DLWProxyStream isConnected] @ 0x100198768
bool __cdecl -[DLWProxyStream isConnected](DLWProxyStream *self, SEL a2)
{
  return (-[DLWBaseStream flags](self, "flags") >> 9) & 1;
}
