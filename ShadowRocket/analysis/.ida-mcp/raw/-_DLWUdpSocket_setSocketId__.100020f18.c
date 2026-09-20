// -[DLWUdpSocket setSocketId:] @ 0x100020f18
void __cdecl -[DLWUdpSocket setSocketId:](DLWUdpSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_socketId, a3);
}
