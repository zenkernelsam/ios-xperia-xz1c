// -[DLWTcpStream suspendRemoteRead] @ 0x100185798
void __cdecl -[DLWTcpStream suspendRemoteRead](DLWTcpStream *self, SEL a2)
{
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x400000);
}
