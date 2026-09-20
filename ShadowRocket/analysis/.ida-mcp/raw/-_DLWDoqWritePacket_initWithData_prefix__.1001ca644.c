// -[DLWDoqWritePacket initWithData:prefix:] @ 0x1001ca644
DLWDoqWritePacket *__cdecl -[DLWDoqWritePacket initWithData:prefix:](DLWDoqWritePacket *self, SEL a2, id a3, bool a4)
{
  _BOOL4 v4; // w21
  id v7; // x19
  DLWDoqWritePacket *v8; // x0
  DLWDoqWritePacket *v9; // x20
  objc_super v11; // [xsp+0h] [xbp-30h] BYREF

  v4 = a4;
  v7 = objc_retain(a3);
  v11.receiver = self;
  v11.super_class = (Class)&OBJC_CLASS___DLWDoqWritePacket;
  v8 = -[DLWDoqWritePacket init](&v11, "init");
  v9 = v8;
  if ( v8 )
  {
    objc_storeStrong((id *)&v8->buffer, a3);
    v9->bytesDone = 0;
    v9->prefix = v4;
    v9->streamId = -1;
    if ( v4 )
    {
      *(_WORD *)v9->prefixBytes = bswap32((unsigned int)objc_msgSend(v7, "length")) >> 16;
      *(_WORD *)&v9->prefixBytes[2] = 0;
      v9->queryId = *(_WORD *)objc_msgSend(objc_retainAutorelease(v7), "bytes");
    }
  }
  objc_release(v7);
  return v9;
}
