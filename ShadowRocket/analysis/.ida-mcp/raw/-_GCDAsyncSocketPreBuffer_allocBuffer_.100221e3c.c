// -[GCDAsyncSocketPreBuffer allocBuffer] @ 0x100221e3c
void __cdecl -[GCDAsyncSocketPreBuffer allocBuffer](GCDAsyncSocketPreBuffer *self, SEL a2)
{
  char *v3; // x0

  if ( !self->preBuffer )
  {
    v3 = (char *)malloc(self->preBufferSize);
    self->preBuffer = v3;
    self->readPointer = v3;
    self->writePointer = v3;
  }
}
