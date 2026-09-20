// -[DLWDoqWritePacket availableBytes] @ 0x1001ca700
unsigned __int64 __cdecl -[DLWDoqWritePacket availableBytes](DLWDoqWritePacket *self, SEL a2)
{
  NSUInteger v3; // x0
  __int64 v4; // x8

  v3 = -[NSData length](self->buffer, "length");
  v4 = 2;
  if ( !self->prefix )
    v4 = 0;
  return v3 - self->bytesDone + v4;
}
