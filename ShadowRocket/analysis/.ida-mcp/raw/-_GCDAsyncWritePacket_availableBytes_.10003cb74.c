// -[GCDAsyncWritePacket availableBytes] @ 0x10003cb74
unsigned __int64 __cdecl -[GCDAsyncWritePacket availableBytes](GCDAsyncWritePacket *self, SEL a2)
{
  return -[NSData length](self->buffer, "length") - self->bytesDone;
}
