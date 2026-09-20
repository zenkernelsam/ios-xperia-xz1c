// -[DLWVmessBackend vlessStreamHandshake] @ 0x1000cf90c size=0x14c
bool __cdecl -[DLWVmessBackend vlessStreamHandshake](DLWVmessBackend *self, SEL a2)
{
  vless_stream_st *vless_stream; // x0
  __int64 v4; // x20
  _BOOL4 v5; // w0
  DLWLogger *v6; // x21
  const char *v7; // x24
  DLWServer *v8; // x22
  NSString *v9; // x23

  vless_stream = self->vless_stream;
  if ( !vless_stream )
  {
LABEL_11:
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x100);
    LOBYTE(v5) = 0;
    return v5;
  }
  v4 = VLESS_STREAM_handshake(vless_stream, a2);
  if ( (v4 & 0x80000000) != 0 )
  {
    if ( byte_100804E10 == 1 )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      if ( ((unsigned __int8)-[DLWBackend flags](self, "flags") & 0x40) != 0 )
        v7 = "vless";
      else
        v7 = "vmess";
      v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v8, "uuid"));
      -[DLWLogger log:format:](
        v6,
        "log:format:",
        3,
        CFSTR("backend %s <%@> vless stream handshake error => %d"),
        v7,
        v9,
        v4);
      objc_release(v9);
      objc_release(v8);
      objc_release(v6);
    }
    goto LABEL_11;
  }
  v5 = -[DLWVmessBackend flushCiphertext](self, "flushCiphertext");
  if ( v5 )
  {
    if ( (unsigned int)VLESS_STREAM_is_enc_finished(self->vless_stream) )
    {
      -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x1000000);
      LOBYTE(v5) = 1;
    }
    else
    {
      LOBYTE(v5) = (_DWORD)v4 == 1;
    }
  }
  return v5;
}