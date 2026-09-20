// -[GCDAsyncSocketPreBuffer reset] @ 0x100222040
void __cdecl -[GCDAsyncSocketPreBuffer reset](GCDAsyncSocketPreBuffer *self, SEL a2)
{
  char *preBuffer; // x8

  preBuffer = self->preBuffer;
  self->readPointer = preBuffer;
  self->writePointer = preBuffer;
}
