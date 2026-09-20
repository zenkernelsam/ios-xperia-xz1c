// -[DLWTcpStream mitmSessionDidProcessData:] @ 0x100185afc size=0x4
// attributes: thunk
void __cdecl -[DLWTcpStream mitmSessionDidProcessData:](DLWTcpStream *self, SEL a2, id a3)
{
  -[DLWTcpStream flushTcpRecved](self, "flushTcpRecved", a3);
}