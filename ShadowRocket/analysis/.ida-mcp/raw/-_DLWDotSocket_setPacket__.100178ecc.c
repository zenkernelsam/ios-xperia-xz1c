// -[DLWDotSocket setPacket:] @ 0x100178ecc size=0x14
void __cdecl -[DLWDotSocket setPacket:](DLWDotSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_packet, a3);
}