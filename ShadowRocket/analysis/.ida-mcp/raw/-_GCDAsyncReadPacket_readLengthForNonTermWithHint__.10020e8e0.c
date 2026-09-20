// -[GCDAsyncReadPacket readLengthForNonTermWithHint:] @ 0x10020e8e0
unsigned __int64 __cdecl -[GCDAsyncReadPacket readLengthForNonTermWithHint:](
        GCDAsyncReadPacket *self,
        SEL a2,
        unsigned __int64 a3)
{
  unsigned __int64 readLength; // x8
  unsigned __int64 v4; // x8

  readLength = self->readLength;
  if ( !readLength )
  {
    readLength = self->maxLength;
    if ( !readLength )
      return a3;
  }
  v4 = readLength - self->bytesDone;
  if ( v4 >= a3 )
    return a3;
  else
    return v4;
}
