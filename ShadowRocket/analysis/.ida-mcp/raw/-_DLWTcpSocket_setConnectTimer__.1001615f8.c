// -[DLWTcpSocket setConnectTimer:] @ 0x1001615f8
void __cdecl -[DLWTcpSocket setConnectTimer:](DLWTcpSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_connectTimer, a3);
}
