// -[GCDAsyncReadPacket .cxx_destruct] @ 0x10020ec64
void __cdecl -[GCDAsyncReadPacket .cxx_destruct](GCDAsyncReadPacket *self, SEL a2)
{
  objc_storeStrong((id *)&self->term, 0);
  objc_storeStrong((id *)&self->buffer, 0);
}
