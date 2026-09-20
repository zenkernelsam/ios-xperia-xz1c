// -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:] @ 0x100221e74
void __cdecl -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](
        GCDAsyncSocketPreBuffer *self,
        SEL a2,
        unsigned __int64 a3)
{
  unsigned __int64 v5; // x0
  unsigned __int64 v6; // x8
  char *preBuffer; // x0
  char *v8; // x21
  char *v9; // x22
  size_t v10; // x20
  char *v11; // x0

  if ( self->preBuffer )
  {
    v5 = -[GCDAsyncSocketPreBuffer availableSpace](self, "availableSpace");
    v6 = a3 - v5;
    if ( a3 > v5 )
    {
      preBuffer = self->preBuffer;
      v8 = (char *)(self->readPointer - preBuffer);
      v9 = (char *)(self->writePointer - preBuffer);
      v10 = self->preBufferSize + v6;
      v11 = (char *)realloc(preBuffer, v10);
      self->preBuffer = v11;
      self->preBufferSize = v10;
      self->readPointer = &v8[(_QWORD)v11];
      self->writePointer = &v9[(_QWORD)v11];
    }
  }
  else
  {
    if ( self->preBufferSize < a3 )
      self->preBufferSize = a3;
    -[GCDAsyncSocketPreBuffer allocBuffer](self, "allocBuffer");
  }
}
