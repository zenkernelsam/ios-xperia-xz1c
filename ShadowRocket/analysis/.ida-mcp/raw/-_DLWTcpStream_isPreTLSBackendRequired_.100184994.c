// -[DLWTcpStream isPreTLSBackendRequired] @ 0x100184994
bool __cdecl -[DLWTcpStream isPreTLSBackendRequired](DLWTcpStream *self, SEL a2)
{
  return (-[DLWBaseStream flags](self, "flags") & 0x40800) != 0
      && (-[DLWBaseStream flags](self, "flags") & 0x10000) == 0;
}
