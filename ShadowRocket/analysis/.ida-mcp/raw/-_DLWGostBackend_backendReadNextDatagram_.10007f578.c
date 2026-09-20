// -[DLWGostBackend backendReadNextDatagram] @ 0x10007f578 size=0x108
id __cdecl -[DLWGostBackend backendReadNextDatagram](DLWGostBackend *self, SEL a2)
{
  unsigned __int8 v3; // w0
  wa_buf_s *buf; // x8
  unsigned __int64 var2; // x9
  char *v6; // x10
  NSData *v7; // x20
  char *var4; // x9
  char *v9; // x2

  v3 = (unsigned __int8)-[DLWBackend flags](self, "flags");
  buf = self->buf;
  if ( (v3 & 1) != 0 )
  {
    var4 = buf->var4;
    if ( (unsigned __int64)(bswap32(*(unsigned __int16 *)var4) >> 16) + 2 <= buf->var2 )
    {
      v9 = var4 + 2;
LABEL_9:
      v7 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v9));
      sub_1000C189C(self->buf, 0);
      return objc_autoreleaseReturnValue(v7);
    }
LABEL_7:
    v7 = 0;
    return objc_autoreleaseReturnValue(v7);
  }
  var2 = buf->var2;
  if ( var2 < 6 )
    goto LABEL_7;
  v6 = buf->var4;
  if ( *v6 == 1 && !v6[1] )
  {
    if ( (unsigned __int64)(bswap32(*((unsigned __int16 *)v6 + 2)) >> 16) + 6 <= var2 )
    {
      -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 1);
      v9 = self->buf->var4 + 6;
      goto LABEL_9;
    }
    goto LABEL_7;
  }
  v7 = 0;
  buf->var2 = 0;
  return objc_autoreleaseReturnValue(v7);
}