// -[DLWXHTTPWritePacket availableBytes] @ 0x1001c498c
unsigned __int64 __cdecl -[DLWXHTTPWritePacket availableBytes](DLWXHTTPWritePacket *self, SEL a2)
{
  return -[NSData length](self->buffer, "length") - self->bytesDone;
}
