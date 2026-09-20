// -[DLWVmessBackend vlessStreamInit] @ 0x1000cf4fc size=0x410
void __cdecl -[DLWVmessBackend vlessStreamInit](DLWVmessBackend *self, SEL a2)
{
  vless_stream_st *v3; // x0
  DLWServer *v4; // x21
  __int64 v5; // x20
  unsigned int v6; // w8
  vless_stream_st *vless_stream; // x0
  DLWLogger *v8; // x20
  const char *v9; // x23
  DLWServer *v10; // x21
  NSString *v11; // x22
  __int64 v12; // x2
  vless_stream_st *v13; // x21
  DLWServer *v14; // x22
  DLWLogger *v15; // x20
  const char *v16; // x24
  DLWServer *v17; // x21
  NSString *v18; // x22
  DLWServer *v19; // x20
  id v20; // x21
  OpenSSLContext *ossl; // x8
  const char *v22; // x24
  const char *v23; // x23
  __int64 v24; // [xsp+10h] [xbp-40h]

  v3 = (vless_stream_st *)VLESS_STREAM_new(-[DLWVmessBackend vlessStreamFree](self, "vlessStreamFree"));
  self->vless_stream = v3;
  if ( !v3 )
  {
    if ( byte_100804E10 == 1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      if ( ((unsigned __int8)-[DLWBackend flags](self, "flags") & 0x40) != 0 )
        v9 = "vless";
      else
        v9 = "vmess";
      v10 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v11 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v10, "uuid"));
      -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("backend %s <%@> vless stream create error"), v9, v11);
      objc_release(v11);
      objc_release(v10);
      objc_release(v8);
    }
    v12 = -[DLWBackend flags](self, "flags") | 0x100;
    goto LABEL_14;
  }
  VLESS_STREAM_set_compact_memory(v3, 1);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v5 = *(_QWORD *)-[DLWServer settings](v4, "settings");
  objc_release(v4);
  v6 = -[DLWBackend flags](self, "flags");
  vless_stream = self->vless_stream;
  if ( (v6 & 0x4000000) == 0 )
  {
    VLESS_STREAM_set_direct_ciphertext(vless_stream, 1);
LABEL_12:
    if ( (VLESS_STREAM_set_enc_ctx(self->vless_stream, v5) & 0x80000000) == 0 )
    {
LABEL_13:
      VLESS_STREAM_set_vless_enable(self->vless_stream, 1);
      v12 = -[DLWBackend flags](self, "flags") | 0x800000;
LABEL_14:
      -[DLWBackend setFlags:](self, "setFlags:", v12);
      return;
    }
LABEL_23:
    if ( byte_100804E10 == 1 )
    {
      v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      if ( ((unsigned __int8)-[DLWBackend flags](self, "flags") & 0x40) != 0 )
        v22 = "vless";
      else
        v22 = "vmess";
      v17 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v18 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v17, "uuid"));
      -[DLWLogger log:format:](
        v15,
        "log:format:",
        3,
        CFSTR("backend %s <%@> vless stream set enc only error => %s"),
        v22,
        v18,
        VLESS_STREAM_get_error_string(self->vless_stream));
LABEL_33:
      objc_release(v18);
      objc_release(v17);
      objc_release(v15);
      goto LABEL_34;
    }
    goto LABEL_34;
  }
  VLESS_STREAM_set_enable_xtls(vless_stream, 1);
  VLESS_STREAM_set_client(self->vless_stream, 1);
  v13 = self->vless_stream;
  v14 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  LODWORD(v13) = VLESS_STREAM_enable_vision(v13, (char *)-[DLWServer settings](v14, "settings") + 32);
  objc_release(v14);
  if ( ((unsigned int)v13 & 0x80000000) != 0 )
  {
    if ( byte_100804E10 == 1 )
    {
      v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      if ( ((unsigned __int8)-[DLWBackend flags](self, "flags") & 0x40) != 0 )
        v16 = "vless";
      else
        v16 = "vmess";
      v17 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v18 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v17, "uuid"));
      -[DLWLogger log:format:](
        v15,
        "log:format:",
        3,
        CFSTR("backend %s <%@> vless stream enable vision error => %s"),
        v16,
        v18,
        VLESS_STREAM_get_error_string(self->vless_stream));
      goto LABEL_33;
    }
    goto LABEL_34;
  }
  if ( v5 )
    goto LABEL_12;
  v19 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v20 = objc_retainAutoreleasedReturnValue(-[DLWServer backendTlsSettings](v19, "backendTlsSettings"));
  self->ossl = -[DLWBackend sslContextWithSettings:](self, "sslContextWithSettings:", v20);
  objc_release(v20);
  objc_release(v19);
  ossl = self->ossl;
  if ( ossl && ossl->var0 )
  {
    if ( (VLESS_STREAM_set_borrowed_ssl(self->vless_stream) & 0x80000000) == 0 )
      goto LABEL_13;
    goto LABEL_23;
  }
  if ( byte_100804E10 == 1 )
  {
    v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    if ( ((unsigned __int8)-[DLWBackend flags](self, "flags") & 0x40) != 0 )
      v23 = "vless";
    else
      v23 = "vmess";
    v17 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v18 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v17, "uuid"));
    -[DLWLogger log:format:](
      v15,
      "log:format:",
      3,
      CFSTR("backend %s <%@> vless stream ssl context error"),
      v23,
      v18,
      v24);
    goto LABEL_33;
  }
LABEL_34:
  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x100);
  -[DLWVmessBackend vlessStreamFree](self, "vlessStreamFree");
}