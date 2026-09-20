// -[GCDAsyncSocketPreBuffer freeWhenDoneData] @ 0x10022212c
id __cdecl -[GCDAsyncSocketPreBuffer freeWhenDoneData](GCDAsyncSocketPreBuffer *self, SEL a2)
{
  char *preBuffer; // x19
  char **p_preBuffer; // x21
  NSData *v4; // x0

  p_preBuffer = &self->preBuffer;
  preBuffer = self->preBuffer;
  if ( self->readPointer == preBuffer )
  {
    v4 = objc_retainAutoreleasedReturnValue(
           +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
             &OBJC_CLASS___NSData,
             "dataWithBytesNoCopy:length:freeWhenDone:",
             preBuffer,
             -[GCDAsyncSocketPreBuffer availableBytes](self, "availableBytes"),
             1));
    *(_OWORD *)p_preBuffer = 0u;
    *((_OWORD *)p_preBuffer + 1) = 0u;
  }
  else
  {
    v4 = 0;
  }
  return objc_autoreleaseReturnValue(v4);
}
