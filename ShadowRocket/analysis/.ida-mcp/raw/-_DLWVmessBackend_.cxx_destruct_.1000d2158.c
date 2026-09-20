// -[DLWVmessBackend .cxx_destruct] @ 0x1000d2158 size=0x40
void __cdecl -[DLWVmessBackend .cxx_destruct](DLWVmessBackend *self, SEL a2)
{
  objc_storeStrong((id *)&self->_packetParser, 0);
  objc_storeStrong((id *)&self->_backend, 0);
}