// -[GCDAsyncSocketPreBuffer didWrite:] @ 0x100222030
void __cdecl -[GCDAsyncSocketPreBuffer didWrite:](GCDAsyncSocketPreBuffer *self, SEL a2, unsigned __int64 a3)
{
  self->writePointer += a3;
}
