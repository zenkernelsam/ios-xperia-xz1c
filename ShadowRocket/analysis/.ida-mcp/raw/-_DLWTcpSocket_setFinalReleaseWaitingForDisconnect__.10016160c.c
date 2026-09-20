// -[DLWTcpSocket setFinalReleaseWaitingForDisconnect:] @ 0x10016160c
void __cdecl -[DLWTcpSocket setFinalReleaseWaitingForDisconnect:](DLWTcpSocket *self, SEL a2, bool a3)
{
  self->_finalReleaseWaitingForDisconnect = a3;
}
