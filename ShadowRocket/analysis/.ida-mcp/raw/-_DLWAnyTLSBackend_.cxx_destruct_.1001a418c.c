// -[DLWAnyTLSBackend .cxx_destruct] @ 0x1001a418c size=0x14
void __cdecl -[DLWAnyTLSBackend .cxx_destruct](DLWAnyTLSBackend *self, SEL a2)
{
  objc_storeStrong((id *)&self->_packetParser, 0);
}