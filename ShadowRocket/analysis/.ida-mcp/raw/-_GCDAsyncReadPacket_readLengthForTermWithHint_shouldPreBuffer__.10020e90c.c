// -[GCDAsyncReadPacket readLengthForTermWithHint:shouldPreBuffer:] @ 0x10020e90c
unsigned __int64 __cdecl -[GCDAsyncReadPacket readLengthForTermWithHint:shouldPreBuffer:](
        GCDAsyncReadPacket *self,
        SEL a2,
        unsigned __int64 a3,
        bool *a4)
{
  char *v4; // x19
  unsigned __int64 maxLength; // x8
  unsigned __int64 v6; // x8

  v4 = (char *)a3;
  maxLength = self->maxLength;
  if ( maxLength )
  {
    v6 = maxLength - self->bytesDone;
    if ( v6 < a3 )
      v4 = (char *)v6;
  }
  if ( a4 )
    *a4 = (char *)-[NSMutableData length](self->buffer, "length") - self->startOffset - self->bytesDone < v4;
  return (unsigned __int64)v4;
}
