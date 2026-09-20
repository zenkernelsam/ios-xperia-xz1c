// -[GCDAsyncWritePacket isWriteDone] @ 0x10022d138
bool __cdecl -[GCDAsyncWritePacket isWriteDone](GCDAsyncWritePacket *self, SEL a2)
{
  NSData *buffer; // x0
  void *v4; // x0
  unsigned __int64 bytesDone; // x8

  buffer = self->buffer;
  if ( buffer )
  {
    v4 = -[NSData length](buffer, "length");
    bytesDone = self->bytesDone;
    if ( v4 == (void *)bytesDone )
      return 1;
  }
  else
  {
    bytesDone = self->bytesDone;
  }
  return bytesDone && bytesDone == self->bytesLength;
}
