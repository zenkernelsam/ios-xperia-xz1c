// -[DLWDohSocket setPacket:] @ 0x1001a9914 size=0x14
void __cdecl -[DLWDohSocket setPacket:](DLWDohSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_packet, a3);
}