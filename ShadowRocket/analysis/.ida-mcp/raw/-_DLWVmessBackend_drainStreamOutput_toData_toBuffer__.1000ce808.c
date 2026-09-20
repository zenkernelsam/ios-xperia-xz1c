// -[DLWVmessBackend drainStreamOutput:toData:toBuffer:] @ 0x1000ce808 size=0x290
bool __cdecl -[DLWVmessBackend drainStreamOutput:toData:toBuffer:](
        DLWVmessBackend *self,
        SEL a2,
        int a3,
        id *a4,
        wa_buf_s *a5)
{
  bool v9; // w25
  vless_stream_st *vless_stream; // x0
  __int64 v11; // x0
  __int64 v12; // x23
  unsigned __int64 v13; // x8
  __int64 v15; // x23
  __int64 v16; // x9
  void *v17; // x0
  id v18; // x8
  unsigned __int64 v19; // x28
  _QWORD *v20; // x27
  vless_stream_st *v21; // x0
  DLWLogger *v23; // x21
  const char *v24; // x25
  DLWServer *v25; // x22
  NSString *v26; // x0
  NSString *v27; // x24
  const char *v28; // x8
  unsigned __int64 v29; // [xsp+28h] [xbp-88h] BYREF
  _OWORD v30[2]; // [xsp+30h] [xbp-80h] BYREF

  if ( !self->vless_stream )
    return 1;
  v9 = ((unsigned __int64)a4 | (unsigned __int64)a5) != 0;
  while ( 1 )
  {
    memset(v30, 0, sizeof(v30));
    v29 = 0;
    vless_stream = self->vless_stream;
    v11 = a3 == 1
        ? VLESS_STREAM_get_ciphertext_sg(vless_stream, v30, &v29)
        : VLESS_STREAM_get_plaintext_sg(vless_stream, v30, &v29);
    v12 = v11;
    v13 = v29;
    if ( (_DWORD)v11 != 1 || v29 == 0 )
      break;
    v15 = 0;
    v16 = 8;
    do
    {
      v15 += *(_QWORD *)((char *)v30 + v16);
      v16 += 16;
      --v13;
    }
    while ( v13 );
    if ( !v15 )
      goto LABEL_28;
    if ( v9 )
    {
      if ( !a4
        || *a4
        || (v17 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSMutableData), "initWithCapacity:", v15),
            v18 = *a4,
            *a4 = v17,
            objc_release(v18),
            v29) )
      {
        v19 = 0;
        v20 = (_QWORD *)v30 + 1;
        do
        {
          if ( *v20 )
          {
            if ( a4 )
              objc_msgSend(*a4, "appendBytes:length:", *(v20 - 1));
            if ( a5 )
              sub_1000C15A0(a5, *(v20 - 1), *v20);
          }
          ++v19;
          v20 += 2;
        }
        while ( v19 < v29 );
      }
    }
    v21 = self->vless_stream;
    if ( a3 == 1 )
      VLESS_STREAM_consume_ciphertext(v21, v15);
    else
      VLESS_STREAM_consume_plaintext(v21, v15);
  }
  if ( (v11 & 0x80000000) == 0 )
  {
LABEL_28:
    VLESS_STREAM_reclaim_memory(self->vless_stream, 0);
    return 1;
  }
  if ( byte_100804E10 == 1 )
  {
    v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    if ( ((unsigned __int8)-[DLWBackend flags](self, "flags") & 0x40) != 0 )
      v24 = "vless";
    else
      v24 = "vmess";
    v25 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v26 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v25, "uuid"));
    v27 = v26;
    v28 = "plaintext";
    if ( a3 == 1 )
      v28 = "ciphertext";
    -[DLWLogger log:format:](
      v23,
      "log:format:",
      3,
      CFSTR("backend %s <%@> vless stream get %s error => %d"),
      v24,
      v26,
      v28,
      v12);
    objc_release(v27);
    objc_release(v25);
    objc_release(v23);
  }
  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x100);
  return 0;
}