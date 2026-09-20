// -[DLWUdpSocket setTimeout:] @ 0x100020f5c
void __cdecl -[DLWUdpSocket setTimeout:](DLWUdpSocket *self, SEL a2, double a3)
{
  self->_timeout = a3;
}
