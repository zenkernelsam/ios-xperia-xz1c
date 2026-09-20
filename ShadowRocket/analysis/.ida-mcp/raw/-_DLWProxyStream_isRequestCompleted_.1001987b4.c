// -[DLWProxyStream isRequestCompleted] @ 0x1001987b4
bool __cdecl -[DLWProxyStream isRequestCompleted](DLWProxyStream *self, SEL a2)
{
  return (-[DLWBaseStream flags](self, "flags") >> 1) & 1;
}
