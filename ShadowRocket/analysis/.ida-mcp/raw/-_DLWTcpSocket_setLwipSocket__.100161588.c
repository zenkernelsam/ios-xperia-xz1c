// -[DLWTcpSocket setLwipSocket:] @ 0x100161588
void __cdecl -[DLWTcpSocket setLwipSocket:](DLWTcpSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_lwipSocket, a3);
}
