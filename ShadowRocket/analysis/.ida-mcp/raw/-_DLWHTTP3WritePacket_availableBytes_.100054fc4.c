// -[DLWHTTP3WritePacket availableBytes] @ 0x100054fc4
unsigned __int64 __cdecl -[DLWHTTP3WritePacket availableBytes](DLWHTTP3WritePacket *self, SEL a2)
{
  return self->totalLength - self->bytesDone;
}
