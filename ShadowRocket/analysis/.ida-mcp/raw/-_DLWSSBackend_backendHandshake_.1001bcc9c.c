// -[DLWSSBackend backendHandshake] @ 0x1001bcc9c size=0x168
bool __cdecl -[DLWSSBackend backendHandshake](DLWSSBackend *self, SEL a2)
{
  DLWWSBackend *v3; // x20
  unsigned __int8 v4; // w21
  bool v5; // w20
  NSData *v6; // x21
  DLWBackendDelegate *v7; // x19
  unsigned __int8 v8; // w20
  unsigned int v9; // w0
  DLWWSBackend *v10; // x19
  __int128 v12; // [xsp+0h] [xbp-50h] BYREF
  __int128 v13; // [xsp+10h] [xbp-40h]
  __int64 v14; // [xsp+20h] [xbp-30h]

  if ( (-[DLWBackend flags](self, "flags") & 0x20) != 0 )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWSSBackend backend](self, "backend"));
    v4 = -[DLWWSBackend headerSent](v3, "headerSent");
    objc_release(v3);
    if ( (v4 & 1) == 0 )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWSSBackend backend](self, "backend"));
      -[DLWWSBackend websocketWriteHandshake](v10, "websocketWriteHandshake");
      objc_release(v10);
      return 0;
    }
  }
  if ( (-[DLWBackend flags](self, "flags") & 0x200) == 0 )
    goto LABEL_4;
  v8 = (unsigned __int8)-[DLWBackend flags](self, "flags");
  v9 = -[DLWBackend flags](self, "flags");
  if ( (v8 & 2) == 0 )
  {
    -[DLWBackend setFlags:](self, "setFlags:", v9 | 2);
    -[DLWBackend httpRequstWrap:](self, "httpRequstWrap:", 0);
    return 0;
  }
  if ( (v9 & 1) == 0 )
    return 0;
LABEL_4:
  if ( (-[DLWBackend flags](self, "flags") & 0x10) != 0 )
    return 1;
  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x10);
  v14 = 0;
  v12 = 0u;
  v13 = 0u;
  -[DLWSSBackend handshakeBuffer:](self, "handshakeBuffer:", &v12);
  v5 = 1;
  v6 = objc_retainAutoreleasedReturnValue(
         +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
           &OBJC_CLASS___NSData,
           "dataWithBytesNoCopy:length:freeWhenDone:",
           v14,
           (_QWORD)v13,
           1));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
  -[DLWBackendDelegate writeProxyWithData:startWriting:](v7, "writeProxyWithData:startWriting:", v6, 1);
  objc_release(v7);
  objc_release(v6);
  return v5;
}