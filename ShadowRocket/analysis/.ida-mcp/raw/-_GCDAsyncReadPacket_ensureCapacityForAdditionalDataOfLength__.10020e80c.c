// -[GCDAsyncReadPacket ensureCapacityForAdditionalDataOfLength:] @ 0x10020e80c
void __cdecl -[GCDAsyncReadPacket ensureCapacityForAdditionalDataOfLength:](
        GCDAsyncReadPacket *self,
        SEL a2,
        unsigned __int64 a3)
{
  char *v5; // x8

  v5 = (char *)-[NSMutableData length](self->buffer, "length") - self->startOffset - self->bytesDone;
  if ( a3 > (unsigned __int64)v5 )
    -[NSMutableData increaseLengthBy:](self->buffer, "increaseLengthBy:", a3 - (_QWORD)v5);
}
