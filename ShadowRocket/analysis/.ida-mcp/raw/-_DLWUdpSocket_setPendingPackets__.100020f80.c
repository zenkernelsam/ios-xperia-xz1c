// -[DLWUdpSocket setPendingPackets:] @ 0x100020f80
void __cdecl -[DLWUdpSocket setPendingPackets:](DLWUdpSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_pendingPackets, a3);
}
