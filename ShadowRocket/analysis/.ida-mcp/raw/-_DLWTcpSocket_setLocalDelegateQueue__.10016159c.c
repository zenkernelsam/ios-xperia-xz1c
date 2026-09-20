// -[DLWTcpSocket setLocalDelegateQueue:] @ 0x10016159c
void __cdecl -[DLWTcpSocket setLocalDelegateQueue:](DLWTcpSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_localDelegateQueue, a3);
}
