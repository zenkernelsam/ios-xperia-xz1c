// -[GCDAsyncReadPacket readLengthForTermWithReadBuffer:availableBytes:found:] @ 0x10020e9e0
unsigned __int64 __cdecl -[GCDAsyncReadPacket readLengthForTermWithReadBuffer:availableBytes:found:](
        GCDAsyncReadPacket *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4,
        bool *a5)
{
  NSUInteger v9; // x0
  unsigned __int64 bytesDone; // x8
  size_t v11; // x22
  unsigned __int64 maxLength; // x9
  unsigned __int64 v13; // x8
  char *v14; // x23
  size_t v15; // x25
  char *v16; // x0
  unsigned __int64 v17; // x8
  unsigned __int64 v18; // x19
  char *v19; // x27
  unsigned __int64 v20; // x20
  unsigned __int64 v21; // x21
  bool v22; // w24
  const char *v24; // [xsp+0h] [xbp-80h] BYREF
  unsigned __int64 v25; // [xsp+8h] [xbp-78h]
  const char **v26; // [xsp+10h] [xbp-70h]
  bool *v27; // [xsp+18h] [xbp-68h]
  const void *v28; // [xsp+20h] [xbp-60h]

  v9 = -[NSData length](self->term, "length");
  bytesDone = self->bytesDone;
  if ( bytesDone + a4 < v9 )
    return a4;
  v11 = v9;
  maxLength = self->maxLength;
  v13 = maxLength - bytesDone;
  if ( v13 >= a4 )
    v13 = a4;
  if ( maxLength )
    a4 = v13;
  v14 = (char *)&v24 - ((v9 + 15) & 0xFFFFFFFFFFFFFFF0LL);
  v28 = -[NSData bytes](self->term, "bytes");
  if ( self->bytesDone >= v11 - 1 )
    v15 = v11 - 1;
  else
    v15 = self->bytesDone;
  v16 = -[NSMutableData mutableBytes](self->buffer, "mutableBytes");
  v17 = a4 - v11 + v15;
  v18 = v17 + 1;
  if ( v17 == -1 )
  {
    v22 = 0;
    if ( a5 )
      goto LABEL_22;
    return a4;
  }
  v26 = &v24;
  v27 = a5;
  v24 = a3;
  v25 = a4;
  a4 = v11 - v15;
  v19 = &v16[self->startOffset + self->bytesDone - v15];
  v20 = 1;
  v21 = v17 + 1;
  v22 = 1;
  while ( 1 )
  {
    if ( v15 )
    {
      memcpy(v14, v19, v15);
      memcpy(&v14[v15], a3, a4);
      if ( !memcmp(v14, v28, v11) )
        goto LABEL_21;
      ++v19;
      --v15;
      ++a4;
      goto LABEL_16;
    }
    if ( !memcmp(a3, v28, v11) )
      break;
    v15 = 0;
    ++a3;
LABEL_16:
    v22 = v20++ < v18;
    if ( !--v21 )
    {
      a4 = v25;
      goto LABEL_21;
    }
  }
  a4 = (unsigned __int64)&a3[v11 - (_QWORD)v24];
LABEL_21:
  a5 = v27;
  if ( v27 )
LABEL_22:
    *a5 = v22;
  return a4;
}
