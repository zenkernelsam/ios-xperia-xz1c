// -[GCDAsyncSocketPreBuffer readBuffer] @ 0x100221f20
char *__cdecl -[GCDAsyncSocketPreBuffer readBuffer](GCDAsyncSocketPreBuffer *self, SEL a2)
{
  if ( !self->preBuffer )
    -[GCDAsyncSocketPreBuffer allocBuffer](self, "allocBuffer");
  return self->readPointer;
}
