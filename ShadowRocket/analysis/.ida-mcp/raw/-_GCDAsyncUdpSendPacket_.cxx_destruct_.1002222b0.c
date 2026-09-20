// -[GCDAsyncUdpSendPacket .cxx_destruct] @ 0x1002222b0
void __cdecl -[GCDAsyncUdpSendPacket .cxx_destruct](GCDAsyncUdpSendPacket *self, SEL a2)
{
  objc_storeStrong((id *)&self->address, 0);
  objc_storeStrong((id *)&self->resolveError, 0);
  objc_storeStrong((id *)&self->resolvedAddresses, 0);
  objc_storeStrong((id *)&self->buffer, 0);
}
