// -[DLWVmessBackend setPacketParser:] @ 0x1000d2144 size=0x14
void __cdecl -[DLWVmessBackend setPacketParser:](DLWVmessBackend *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_packetParser, a3);
}