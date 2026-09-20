// -[DLWHysteriaBackend backendHandshake] @ 0x100148224 size=0x190
bool __cdecl -[DLWHysteriaBackend backendHandshake](DLWHysteriaBackend *self, SEL a2)
{
  NSMutableData *v3; // x20
  NSString *v4; // x20
  const char *v5; // x21
  unsigned int v6; // w21
  NSString *v7; // x22
  DLWBackendDelegate *v8; // x21
  __int16 v11; // [xsp+Ch] [xbp-24h] BYREF
  __int16 v12; // [xsp+Eh] [xbp-22h] BYREF

  if ( (-[DLWBackend flags](self, "flags") & 1) == 0 )
  {
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 1);
    if ( -[DLWBackend isDatagram](self, "isDatagram") )
    {
      v3 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &unk_10055F994, 5));
    }
    else
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWBackend host](self, "host"));
      v5 = -[NSString UTF8String](objc_retainAutorelease(v4), "UTF8String");
      objc_release(v4);
      v6 = strlen(v5);
      v3 = objc_retainAutoreleasedReturnValue(
             +[NSMutableData dataWithCapacity:](
               &OBJC_CLASS___NSMutableData,
               "dataWithCapacity:",
               (unsigned int)(unsigned __int16)v6 + 5));
      -[NSMutableData appendBytes:length:](v3, "appendBytes:length:", &unk_10055F99A, 1);
      v12 = bswap32(v6) >> 16;
      -[NSMutableData appendBytes:length:](v3, "appendBytes:length:", &v12, 2);
      if ( (_WORD)v6 )
      {
        v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend host](self, "host"));
        -[NSMutableData appendBytes:length:](
          v3,
          "appendBytes:length:",
          -[NSString UTF8String](objc_retainAutorelease(v7), "UTF8String"),
          (unsigned __int16)v6);
        objc_release(v7);
      }
      v11 = __rev16(-[DLWBackend port](self, "port"));
      -[NSMutableData appendBytes:length:](v3, "appendBytes:length:", &v11, 2);
    }
    v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
    -[DLWBackendDelegate writeProxyWithData:startWriting:](v8, "writeProxyWithData:startWriting:", v3, 1);
    objc_release(v8);
    objc_release(v3);
  }
  return (-[DLWBackend flags](self, "flags") >> 1) & 1;
}