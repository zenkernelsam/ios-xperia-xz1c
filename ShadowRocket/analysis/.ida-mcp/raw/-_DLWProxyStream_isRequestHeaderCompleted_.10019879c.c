// -[DLWProxyStream isRequestHeaderCompleted] @ 0x10019879c
bool __cdecl -[DLWProxyStream isRequestHeaderCompleted](DLWProxyStream *self, SEL a2)
{
  return (-[DLWBaseStream flags](self, "flags") >> 2) & 1;
}
