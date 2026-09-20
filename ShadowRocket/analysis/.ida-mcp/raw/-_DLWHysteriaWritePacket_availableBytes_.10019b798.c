// -[DLWHysteriaWritePacket availableBytes] @ 0x10019b798
unsigned __int64 __cdecl -[DLWHysteriaWritePacket availableBytes](DLWHysteriaWritePacket *self, SEL a2)
{
  return -[NSData length](self->buffer, "length") - self->bytesDone;
}
