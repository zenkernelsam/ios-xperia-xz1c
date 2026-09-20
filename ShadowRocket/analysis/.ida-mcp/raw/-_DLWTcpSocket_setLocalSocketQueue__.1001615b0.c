// -[DLWTcpSocket setLocalSocketQueue:] @ 0x1001615b0
void __cdecl -[DLWTcpSocket setLocalSocketQueue:](DLWTcpSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_localSocketQueue, a3);
}
