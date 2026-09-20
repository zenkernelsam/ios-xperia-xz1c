// -[DLWVmessBackend backendConnectWithHost:onPort:isConnect:] @ 0x1000cfb74 size=0x658
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWVmessBackend backendConnectWithHost:onPort:isConnect:](
        DLWVmessBackend *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        bool a5)
{
  _BOOL8 v5; // x20
  __int64 v6; // x21
  DLWServer *v8; // x21
  wa_crypto_settings_s *v9; // x20
  DLWServer *v10; // x21
  unsigned int v11; // w22
  DLWServer *v12; // x21
  unsigned __int16 v13; // w22
  DLWServer *v14; // x21
  DLWServer *v15; // x22
  _BOOL4 v16; // w26
  DLWServer *v17; // x21
  NSString *v18; // x22
  unsigned int v19; // w23
  unsigned __int64 v20; // x2
  DLWServer *v21; // x21
  NSString *v22; // x22
  unsigned int v23; // w23
  DLWServer *v24; // x21
  NSString *v25; // x22
  unsigned int v26; // w23
  DLWServer *v27; // x21
  NSString *v28; // x22
  unsigned int v29; // w23
  unsigned __int64 v30; // x2
  DLWServer *v31; // x21
  NSString *v32; // x22
  DLWServer *v33; // x21
  unsigned int v34; // w22
  DLWServer *v35; // x23
  NSString *v36; // x24
  unsigned int v37; // w25
  int v38; // w8
  $BA7A08443E6A9D080E6E3C303634271E *v39; // x0
  DLWServer *v40; // x20
  unsigned int v41; // w21
  unsigned __int8 v42; // w21
  DLWServer *v43; // x22
  unsigned int v44; // w20
  int v45; // w20
  DLWServer *v47; // x21
  NSString *v48; // x22
  unsigned int v49; // w23

  v5 = a5;
  v6 = a4;
  -[DLWBackend setHost:](self, "setHost:", a3);
  -[DLWBackend setPort:](self, "setPort:", v6);
  -[DLWBackend setIsConnect:](self, "setIsConnect:", v5);
  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") & 0x800);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v9 = -[DLWServer settings](v8, "settings");
  objc_release(v8);
  if ( (-[DLWBackend flags](self, "flags") & 0x800) == 0 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v11 = -[DLWServer mux](v10, "mux");
    objc_release(v10);
    if ( v11 )
      -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x400);
  }
  v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  if ( -[DLWServer tls](v12, "tls") )
  {
    v13 = (unsigned __int16)-[DLWBackend flags](self, "flags");
    objc_release(v12);
    if ( (v13 & 0x400) == 0 )
      -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x1000);
  }
  else
  {
    objc_release(v12);
  }
  v14 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  if ( -[DLWServer xtls](v14, "xtls") )
  {
    if ( -[DLWBackend isDatagram](self, "isDatagram") )
    {
      v15 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v16 = -[DLWServer udp](v15, "udp") == 3 && (-[DLWBackend flags](self, "flags") & 0x400) == 0;
      objc_release(v15);
    }
    else
    {
      v16 = (-[DLWBackend flags](self, "flags") & 0x400) == 0;
    }
  }
  else
  {
    v16 = 0;
  }
  objc_release(v14);
  v17 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v18 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v17, "obfs"));
  v19 = -[NSString isEqualToString:](v18, "isEqualToString:", CFSTR("websocket"));
  objc_release(v18);
  objc_release(v17);
  if ( v19 )
  {
    v20 = -[DLWBackend flags](self, "flags") | 0x20;
    goto LABEL_32;
  }
  v21 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v22 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v21, "obfs"));
  v23 = -[NSString isEqualToString:](v22, "isEqualToString:", CFSTR("http"));
  objc_release(v22);
  objc_release(v21);
  if ( v23 )
  {
    v20 = -[DLWBackend flags](self, "flags") | 0x10;
    goto LABEL_32;
  }
  v24 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v25 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v24, "obfs"));
  v26 = -[NSString isEqualToString:](v25, "isEqualToString:", CFSTR("httpupgrade"));
  objc_release(v25);
  objc_release(v24);
  if ( v26 )
  {
    v20 = -[DLWBackend flags](self, "flags") | 0x40000;
    goto LABEL_32;
  }
  v27 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v28 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v27, "obfs"));
  v29 = -[NSString isEqualToString:](v28, "isEqualToString:", CFSTR("mkcp"));
  objc_release(v28);
  objc_release(v27);
  if ( v29 )
  {
    if ( (-[DLWBackend flags](self, "flags") & 0x800) != 0 )
    {
      v33 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v34 = -[DLWServer tls](v33, "tls");
      objc_release(v33);
      if ( !v34 )
      {
LABEL_33:
        v38 = 0;
        goto LABEL_34;
      }
      v20 = -[DLWBackend flags](self, "flags") | 0x1000;
LABEL_32:
      -[DLWBackend setFlags:](self, "setFlags:", v20);
      goto LABEL_33;
    }
    v30 = -[DLWBackend flags](self, "flags") | 0x400;
LABEL_31:
    -[DLWBackend setFlags:](self, "setFlags:", v30);
    v20 = -[DLWBackend flags](self, "flags") & 0xFFFFEFFF;
    goto LABEL_32;
  }
  v31 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v32 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v31, "obfs"));
  if ( -[NSString isEqualToString:](v32, "isEqualToString:", CFSTR("h2")) )
  {
    objc_release(v32);
    objc_release(v31);
LABEL_30:
    v30 = -[DLWBackend flags](self, "flags") & 0xFFFFFBFF;
    goto LABEL_31;
  }
  v35 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v36 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v35, "obfs"));
  v37 = -[NSString isEqualToString:](v36, "isEqualToString:", CFSTR("grpc"));
  objc_release(v36);
  objc_release(v35);
  objc_release(v32);
  objc_release(v31);
  if ( v37 )
    goto LABEL_30;
  v47 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v48 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v47, "obfs"));
  v49 = -[NSString isEqualToString:](v48, "isEqualToString:", CFSTR("quic"));
  objc_release(v48);
  objc_release(v47);
  if ( v49 )
  {
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x1000);
    v20 = -[DLWBackend flags](self, "flags") | 0x200000;
    goto LABEL_32;
  }
  v38 = 1;
LABEL_34:
  if ( v9->var7 == 1 )
  {
    if ( v9->var0 )
    {
      -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x2000000);
      if ( !v16 )
        goto LABEL_47;
    }
    else if ( (v38 & v16) != 1 )
    {
LABEL_47:
      -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x40);
      if ( (-[DLWBackend flags](self, "flags") & 0x400) != 0 || (-[DLWBackend flags](self, "flags") & 0x6000000) == 0 )
        -[DLWVmessBackend vlessStreamFree](self, "vlessStreamFree");
      else
        -[DLWVmessBackend vlessStreamInit](self, "vlessStreamInit");
      goto LABEL_51;
    }
    if ( (-[DLWBackend flags](self, "flags") & 0x1000) != 0 )
      -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x2000);
    v40 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v41 = -[DLWServer xtls](v40, "xtls");
    objc_release(v40);
    if ( v41 == 2 )
    {
      -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x4000000);
      if ( (-[DLWBackend flags](self, "flags") & 0x2000000) != 0 )
        -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x2000);
    }
    goto LABEL_47;
  }
  if ( (-[DLWBackend flags](self, "flags") & 0x400) == 0 && !self->encryptor )
  {
    self->encryptor = ($BA7A08443E6A9D080E6E3C303634271E *)sub_1001D1958(-[DLWBackend isDatagram](self, "isDatagram"));
    v39 = ($BA7A08443E6A9D080E6E3C303634271E *)sub_1001D1958(-[DLWBackend isDatagram](self, "isDatagram"));
    self->decryptor = v39;
    sub_1001D19E0(v9, self->encryptor, v39);
  }
LABEL_51:
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
  {
    v42 = (unsigned __int8)-[DLWBackend flags](self, "flags");
    v43 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v44 = -[DLWServer udp](v43, "udp");
    objc_release(v43);
    if ( (v42 & 0x40) != 0 )
    {
      if ( v44 == 3 )
      {
        v45 = 0x100000;
        goto LABEL_57;
      }
    }
    else if ( v44 == 2 )
    {
      v45 = 0x80000;
LABEL_57:
      -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | v45);
    }
  }
  return 1;
}