// -[DLWTcpStream writeRemoteWithData:] @ 0x1001854dc
// attributes: thunk
void __cdecl -[DLWTcpStream writeRemoteWithData:](DLWTcpStream *self, SEL a2, id a3)
{
  -[DLWTcpStream writeSocketWithData:](self, "writeSocketWithData:", a3);
}
