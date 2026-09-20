// -[DLWTUICWritePacket availableBytes] @ 0x1000954e0
unsigned __int64 __cdecl -[DLWTUICWritePacket availableBytes](DLWTUICWritePacket *self, SEL a2)
{
  return -[NSData length](self->buffer, "length") - self->bytesDone;
}
