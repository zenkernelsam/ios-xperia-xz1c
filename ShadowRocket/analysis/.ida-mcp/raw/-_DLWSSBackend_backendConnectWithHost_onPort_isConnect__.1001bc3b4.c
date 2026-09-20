// -[DLWSSBackend backendConnectWithHost:onPort:isConnect:] @ 0x1001bc3b4 size=0x418
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWSSBackend backendConnectWithHost:onPort:isConnect:](
        DLWSSBackend *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        bool a5)
{
  _BOOL8 v5; // x20
  __int64 v6; // x21
  DLWServer *v8; // x20
  wa_crypto_settings_s *v9; // x21
  wa_shadowsocks_crypto_s *v10; // x0
  DLWServer *v11; // x20
  NSString *v12; // x21
  DLWServer *v13; // x22
  NSString *v14; // x23
  unsigned int v15; // w24
  __int64 v16; // x2
  DLWServer *v18; // x20
  NSString *v19; // x21
  unsigned int v20; // w22
  DLWServer *v21; // x20
  NSString *v22; // x21
  unsigned int v23; // w22
  DLWServer *v24; // x20
  NSString *v25; // x21
  unsigned int v26; // w22
  DLWServer *v27; // x20
  NSString *v28; // x21
  DLWServer *v29; // x22
  NSString *v30; // x23
  unsigned int v31; // w24
  DLWServer *v32; // x20
  NSString *v33; // x21
  unsigned int v34; // w22
  DLWServer *v35; // x20
  NSString *v36; // x21
  unsigned int v37; // w22

  v5 = a5;
  v6 = a4;
  -[DLWBackend setHost:](self, "setHost:", a3);
  -[DLWBackend setPort:](self, "setPort:", v6);
  -[DLWBackend setIsConnect:](self, "setIsConnect:", v5);
  -[DLWBackend setFlags:](self, "setFlags:", 0);
  if ( !self->encryptor )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v9 = -[DLWServer settings](v8, "settings");
    objc_release(v8);
    self->encryptor = (wa_shadowsocks_crypto_s *)sub_10017B274(v9, 1);
    v10 = (wa_shadowsocks_crypto_s *)sub_10017B274(v9, 0);
    self->decryptor = v10;
    sub_10017B458(self->encryptor, v10);
  }
  v11 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v12 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v11, "obfs"));
  if ( -[NSString isEqualToString:](v12, "isEqualToString:", CFSTR("http")) )
  {
    objc_release(v12);
    objc_release(v11);
LABEL_6:
    v16 = -[DLWBackend flags](self, "flags") | 4;
    goto LABEL_7;
  }
  v13 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v14 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v13, "obfs"));
  v15 = -[NSString isEqualToString:](v14, "isEqualToString:", CFSTR("cdn"));
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  objc_release(v11);
  if ( v15 )
    goto LABEL_6;
  v18 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v19 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v18, "obfs"));
  v20 = -[NSString isEqualToString:](v19, "isEqualToString:", CFSTR("httpupgrade"));
  objc_release(v19);
  objc_release(v18);
  if ( v20 )
  {
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 4);
    v16 = -[DLWBackend flags](self, "flags") | 0x200;
  }
  else
  {
    v21 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v22 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v21, "obfs"));
    v23 = -[NSString isEqualToString:](v22, "isEqualToString:", CFSTR("h1"));
    objc_release(v22);
    objc_release(v21);
    if ( v23 )
    {
      -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 4);
      v16 = -[DLWBackend flags](self, "flags") | 0x40;
    }
    else
    {
      v24 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v25 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v24, "obfs"));
      v26 = -[NSString isEqualToString:](v25, "isEqualToString:", CFSTR("tls"));
      objc_release(v25);
      objc_release(v24);
      if ( v26 )
      {
        self->tls = (wa_obfs_s *)sub_10014E5D8(-[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](
                                                                                            self,
                                                                                            "flags") | 8));
        return 1;
      }
      v27 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v28 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v27, "obfs"));
      if ( -[NSString isEqualToString:](v28, "isEqualToString:", CFSTR("websocket")) )
      {
        objc_release(v28);
        objc_release(v27);
      }
      else
      {
        v29 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
        v30 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v29, "obfs"));
        v31 = -[NSString isEqualToString:](v30, "isEqualToString:", CFSTR("ws"));
        objc_release(v30);
        objc_release(v29);
        objc_release(v28);
        objc_release(v27);
        if ( !v31 )
        {
          v32 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v33 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v32, "obfs"));
          v34 = -[NSString isEqualToString:](v33, "isEqualToString:", CFSTR("wss"));
          objc_release(v33);
          objc_release(v32);
          if ( !v34 )
          {
            v35 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
            v36 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v35, "obfs"));
            v37 = -[NSString isEqualToString:](v36, "isEqualToString:", CFSTR("ssl"));
            objc_release(v36);
            objc_release(v35);
            if ( !v37 )
              return 1;
            v16 = -[DLWBackend flags](self, "flags") | 0x80;
            goto LABEL_7;
          }
          -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x80);
        }
      }
      v16 = -[DLWBackend flags](self, "flags") | 0x20;
    }
  }
LABEL_7:
  -[DLWBackend setFlags:](self, "setFlags:", v16);
  return 1;
}