// -[DLWUdpSocket setAddress:] @ 0x100020f6c
void __cdecl -[DLWUdpSocket setAddress:](DLWUdpSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_address, a3);
}
