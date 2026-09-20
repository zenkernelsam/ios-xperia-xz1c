// -[DLWSSHBackend backendHandshake] @ 0x1001d0d5c size=0x1a0
bool __cdecl -[DLWSSHBackend backendHandshake](DLWSSHBackend *self, SEL a2)
{
  unsigned int flags; // w24
  NSString *v4; // x21
  const char *v5; // x20
  __uint8_t v6; // w9
  unsigned int v7; // w20
  NSString *v8; // x22
  const char *v9; // x21
  size_t v10; // x22
  _WORD *v11; // x23
  NSData *v12; // x20
  DLWBackendDelegate *v13; // x19

  flags = self->flags;
  if ( (flags & 3) == 0 )
  {
    self->flags = flags | 1;
    if ( -[DLWBackend isDatagram](self, "isDatagram") )
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWBackend host](self, "host"));
      v5 = -[NSString UTF8String](objc_retainAutorelease(v4), "UTF8String");
      objc_release(v4);
      if ( inet_pton(2, v5, &self->connId + 1) )
      {
        v6 = 1;
      }
      else if ( inet_pton(30, v5, &self->connId + 1) )
      {
        v6 = 4;
      }
      else
      {
        v6 = 3;
      }
      self->addr.var0.dst6.__u6_addr8[14] = v6;
      v9 = "127.0.0.1";
      v7 = 7300;
    }
    else
    {
      v7 = -[DLWBackend port](self, "port");
      v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend host](self, "host"));
      v9 = -[NSString UTF8String](objc_retainAutorelease(v8), "UTF8String");
      objc_release(v8);
    }
    v10 = strlen(v9);
    v11 = malloc(v10 + 3);
    *v11 = __rev16(v7);
    memcpy(v11 + 1, v9, v10);
    *((_BYTE *)v11 + v10 + 2) = 0;
    v12 = objc_retainAutoreleasedReturnValue(
            +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
              &OBJC_CLASS___NSData,
              "dataWithBytesNoCopy:length:freeWhenDone:",
              v11,
              v10 + 3,
              1));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
    -[DLWBackendDelegate writeProxyWithData:startWriting:](v13, "writeProxyWithData:startWriting:", v12, 1);
    objc_release(v13);
    objc_release(v12);
  }
  return (flags >> 1) & 1;
}