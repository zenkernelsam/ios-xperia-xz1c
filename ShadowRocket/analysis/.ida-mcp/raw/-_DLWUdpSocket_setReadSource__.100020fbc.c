// -[DLWUdpSocket setReadSource:] @ 0x100020fbc
void __cdecl -[DLWUdpSocket setReadSource:](DLWUdpSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_readSource, a3);
}
