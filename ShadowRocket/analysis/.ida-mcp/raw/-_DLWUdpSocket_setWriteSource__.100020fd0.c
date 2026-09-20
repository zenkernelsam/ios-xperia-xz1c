// -[DLWUdpSocket setWriteSource:] @ 0x100020fd0
void __cdecl -[DLWUdpSocket setWriteSource:](DLWUdpSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_writeSource, a3);
}
