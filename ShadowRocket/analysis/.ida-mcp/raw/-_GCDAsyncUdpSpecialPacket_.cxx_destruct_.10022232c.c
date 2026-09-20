// -[GCDAsyncUdpSpecialPacket .cxx_destruct] @ 0x10022232c
void __cdecl -[GCDAsyncUdpSpecialPacket .cxx_destruct](GCDAsyncUdpSpecialPacket *self, SEL a2)
{
  objc_storeStrong((id *)&self->error, 0);
  objc_storeStrong((id *)&self->addresses, 0);
}
