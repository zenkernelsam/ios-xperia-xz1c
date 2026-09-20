// -[DLWProxyStream isResponseHeaderCompleted] @ 0x1001987cc
bool __cdecl -[DLWProxyStream isResponseHeaderCompleted](DLWProxyStream *self, SEL a2)
{
  return (-[DLWBaseStream flags](self, "flags") >> 5) & 1;
}
