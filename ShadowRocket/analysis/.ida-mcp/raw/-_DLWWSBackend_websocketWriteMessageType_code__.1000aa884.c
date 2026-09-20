// -[DLWWSBackend websocketWriteMessageType:code:] @ 0x1000aa884 size=0xf4
void __cdecl -[DLWWSBackend websocketWriteMessageType:code:](
        DLWWSBackend *self,
        SEL a2,
        unsigned __int8 a3,
        unsigned __int16 a4)
{
  unsigned int v4; // w22
  int v5; // w23
  size_t v7; // x20
  char *v8; // x21
  NSData *v9; // x20
  DLWBackendDelegate *v10; // x19

  v4 = a4;
  v5 = a3;
  if ( a3 == 8 )
    v7 = 8;
  else
    v7 = 6;
  v8 = (char *)malloc(v7);
  *v8 = v5 | 0x80;
  arc4random_buf(v8 + 2, 4u);
  if ( v5 == 8 )
  {
    v8[1] = -126;
    *((_WORD *)v8 + 3) = __rev16(v4);
    v8[6] = v8[2] ^ (bswap32(v4) >> 16);
    v8[7] ^= v8[3];
  }
  else
  {
    v8[1] = 0x80;
  }
  v9 = objc_retainAutoreleasedReturnValue(
         +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
           &OBJC_CLASS___NSData,
           "dataWithBytesNoCopy:length:freeWhenDone:",
           v8,
           v7,
           1));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
  -[DLWBackendDelegate writeProxyWithData:startWriting:](v10, "writeProxyWithData:startWriting:", v9, 0);
  objc_release(v10);
  objc_release(v9);
}