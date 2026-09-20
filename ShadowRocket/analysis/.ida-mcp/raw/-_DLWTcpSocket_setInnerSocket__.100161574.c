// -[DLWTcpSocket setInnerSocket:] @ 0x100161574
void __cdecl -[DLWTcpSocket setInnerSocket:](DLWTcpSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_innerSocket, a3);
}
