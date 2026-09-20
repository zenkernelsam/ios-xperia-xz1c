// -[DLWTrojanBackend backendConnectWithHost:onPort:isConnect:] @ 0x10013e2a0 size=0x468
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWTrojanBackend backendConnectWithHost:onPort:isConnect:](
        DLWTrojanBackend *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        bool a5)
{
  _BOOL8 v5; // x20
  __int64 v6; // x21
  id v8; // x22
  void *v9; // x20
  DLWLogger *v10; // x20
  DLWServer *v11; // x21
  NSString *v12; // x22
  DLWServer *v13; // x20
  unsigned __int8 v14; // w21
  DLWServer *v15; // x20
  NSString *v16; // x21
  unsigned int v17; // w22
  int v18; // w24
  const __CFString *v19; // x20
  DLWServer *v20; // x20
  NSString *v21; // x21
  unsigned int v22; // w22
  DLWLogger *v23; // x21
  DLWServer *v24; // x22
  NSString *v25; // x23
  DLWServer *v26; // x20
  __int64 v27; // x21
  DLWLogger *v28; // x20
  DLWServer *v29; // x21
  NSString *v30; // x22
  DLWServer *v31; // x20
  __int64 v32; // x21
  wa_shadowsocks_crypto_s *encryptor; // x20
  wa_buf_s *v34; // x0
  DLWServer *v35; // x20
  int v36; // w21

  v5 = a5;
  v6 = a4;
  v8 = objc_retain(a3);
  -[DLWBackend setHost:](self, "setHost:", v8);
  -[DLWBackend setPort:](self, "setPort:", v6);
  -[DLWBackend setIsConnect:](self, "setIsConnect:", v5);
  -[DLWBackend setFlags:](self, "setFlags:", 0);
  v9 = objc_msgSend(objc_retainAutorelease(v8), "UTF8String");
  objc_release(v8);
  if ( !v9 && byte_100804E10 == 1 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v11, "uuid"));
    -[DLWLogger log:format:](v10, "log:format:", 0, CFSTR("backend trojan <%@> host error"), v12);
    objc_release(v12);
    objc_release(v11);
    objc_release(v10);
  }
  v13 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v14 = -[DLWServer mux](v13, "mux");
  objc_release(v13);
  if ( (v14 & 1) == 0 )
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v16 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v15, "obfs"));
    v17 = -[NSString isEqualToString:](v16, "isEqualToString:", CFSTR("websocket"));
    objc_release(v16);
    objc_release(v15);
    if ( v17 )
    {
      v18 = 2;
      if ( (byte_100804E10 & 1) != 0 )
      {
        v19 = CFSTR("backend trojan <%@> enable websocket");
LABEL_11:
        v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v24 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
        v25 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v24, "uuid"));
        -[DLWLogger log:format:](v23, "log:format:", 3, v19, v25);
        objc_release(v25);
        objc_release(v24);
        objc_release(v23);
      }
    }
    else
    {
      v20 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v21 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v20, "obfs"));
      v22 = -[NSString isEqualToString:](v21, "isEqualToString:", CFSTR("httpupgrade"));
      objc_release(v21);
      objc_release(v20);
      if ( !v22 )
        goto LABEL_13;
      v18 = 32;
      if ( byte_100804E10 == 1 )
      {
        v19 = CFSTR("backend trojan <%@> enable httpupgrade");
        goto LABEL_11;
      }
    }
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | v18);
LABEL_13:
    v26 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v27 = *(_QWORD *)-[DLWServer settings](v26, "settings");
    objc_release(v26);
    if ( v27 )
    {
      if ( byte_100804E10 == 1 )
      {
        v28 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v29 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
        v30 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v29, "uuid"));
        -[DLWLogger log:format:](v28, "log:format:", 3, CFSTR("backend trojan <%@> enable shadowsocks encryption"), v30);
        objc_release(v30);
        objc_release(v29);
        objc_release(v28);
      }
      -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 4);
      if ( !self->encryptor )
      {
        v31 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
        v32 = *(_QWORD *)-[DLWServer settings](v31, "settings");
        objc_release(v31);
        self->encryptor = (wa_shadowsocks_crypto_s *)sub_10017B274(v32, 1);
        self->decryptor = (wa_shadowsocks_crypto_s *)sub_10017B274(v32, 0);
        if ( ((unsigned __int8)-[DLWBackend flags](self, "flags") & 0x22) == 0 )
        {
          encryptor = self->encryptor;
          encryptor->var11[arc4random_uniform(encryptor->var6)] = 10;
        }
      }
    }
  }
  if ( -[DLWBackend isDatagram](self, "isDatagram") && !self->buf )
  {
    v34 = (wa_buf_s *)calloc(1u, 0x28u);
    self->buf = v34;
    sub_1000C14E4(v34, 4096);
  }
  v35 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  if ( -[DLWServer xtls](v35, "xtls") && !-[DLWBackend isDatagram](self, "isDatagram") )
  {
    v36 = (unsigned __int8)-[DLWBackend flags](self, "flags") & 0x26;
    objc_release(v35);
    if ( !v36 )
      -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 8);
  }
  else
  {
    objc_release(v35);
  }
  return 1;
}