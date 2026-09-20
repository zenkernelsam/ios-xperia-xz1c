// -[DLWTcpStream suspendLocalRead] @ 0x1001856bc
void __cdecl -[DLWTcpStream suspendLocalRead](DLWTcpStream *self, SEL a2)
{
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x20000000);
}
