// -[DLWProxyStream isResponseCompleted] @ 0x1001987e4
bool __cdecl -[DLWProxyStream isResponseCompleted](DLWProxyStream *self, SEL a2)
{
  return (-[DLWBaseStream flags](self, "flags") >> 3) & 1;
}
