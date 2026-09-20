// -[DLWAnyTLSBackend setPacketParser:] @ 0x1001a4178 size=0x14
void __cdecl -[DLWAnyTLSBackend setPacketParser:](DLWAnyTLSBackend *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_packetParser, a3);
}