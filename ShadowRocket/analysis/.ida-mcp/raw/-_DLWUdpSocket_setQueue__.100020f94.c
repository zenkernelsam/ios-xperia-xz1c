// -[DLWUdpSocket setQueue:] @ 0x100020f94
void __cdecl -[DLWUdpSocket setQueue:](DLWUdpSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_queue, a3);
}
