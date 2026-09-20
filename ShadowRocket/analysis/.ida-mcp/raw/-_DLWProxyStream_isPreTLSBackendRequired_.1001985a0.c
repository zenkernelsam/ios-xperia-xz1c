// -[DLWProxyStream isPreTLSBackendRequired] @ 0x1001985a0
bool __cdecl -[DLWProxyStream isPreTLSBackendRequired](DLWProxyStream *self, SEL a2)
{
  return (-[DLWBaseStream flags](self, "flags") & 0x40800) != 0
      && (-[DLWBaseStream flags](self, "flags") & 0x10000) == 0;
}
