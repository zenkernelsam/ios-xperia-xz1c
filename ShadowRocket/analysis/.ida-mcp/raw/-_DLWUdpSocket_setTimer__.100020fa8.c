// -[DLWUdpSocket setTimer:] @ 0x100020fa8
void __cdecl -[DLWUdpSocket setTimer:](DLWUdpSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_timer, a3);
}
