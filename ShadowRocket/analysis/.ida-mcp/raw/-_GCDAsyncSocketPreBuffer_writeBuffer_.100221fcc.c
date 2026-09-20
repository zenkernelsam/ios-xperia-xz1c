// -[GCDAsyncSocketPreBuffer writeBuffer] @ 0x100221fcc
char *__cdecl -[GCDAsyncSocketPreBuffer writeBuffer](GCDAsyncSocketPreBuffer *self, SEL a2)
{
  if ( !self->preBuffer )
    -[GCDAsyncSocketPreBuffer allocBuffer](self, "allocBuffer");
  return self->writePointer;
}
