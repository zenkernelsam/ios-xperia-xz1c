// -[DLWDotSocket setPackets:] @ 0x100178ea8 size=0x14
void __cdecl -[DLWDotSocket setPackets:](DLWDotSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_packets, a3);
}