// -[DLWServer supportsMux] @ 0x1000657bc
bool __cdecl -[DLWServer supportsMux](DLWServer *self, SEL a2)
{
  bool result; // w0
  NSString *v4; // x21
  unsigned __int8 v5; // w20
  NSString *v6; // x22
  __int64 v7; // x21
  int v8; // w9
  unsigned __int8 v9; // w8
  NSString *v10; // x20
  NSString *v11; // x21
  NSString *v12; // x22
  NSString *v13; // x23
  NSString *v14; // x24
  NSString *v15; // x25
  NSString *v16; // x26
  NSString *v17; // x27
  NSString *v18; // x28
  NSString *v19; // x28
  int v20; // w8
  NSString *v21; // [xsp+0h] [xbp-80h]
  unsigned __int8 v22; // [xsp+Ch] [xbp-74h]
  NSString *v23; // [xsp+18h] [xbp-68h]

  if ( (*(_DWORD *)&self->support & 3) != 0 )
    return (*(_DWORD *)&self->support & 3) == 2;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  v5 = -[NSString isEqualToString:](v4, "isEqualToString:", CFSTR("Snell"));
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServer proto](self, "proto"));
  v7 = -[NSString integerValue](v6, "integerValue");
  objc_release(v6);
  if ( -[DLWServer mux](self, "mux") )
  {
    if ( -[DLWServer xtls](self, "xtls") )
      v8 = 1;
    else
      v8 = v5 & (v7 < 4);
    if ( v8 != 1 || (v5 & (v7 == 2)) != 0 )
      goto LABEL_34;
  }
  else
  {
    if ( v7 == 2 )
      v9 = v5;
    else
      v9 = 0;
    if ( (v9 & 1) != 0 )
      goto LABEL_34;
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString hasPrefix:](v10, "hasPrefix:", CFSTR("Hysteria")) )
    goto LABEL_33;
  v11 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v11, "isEqualToString:", CFSTR("TUIC")) )
  {
LABEL_32:
    objc_release(v11);
LABEL_33:
    objc_release(v10);
    goto LABEL_34;
  }
  v12 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v12, "isEqualToString:", CFSTR("Mieru")) )
  {
LABEL_31:
    objc_release(v12);
    goto LABEL_32;
  }
  v13 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v13, "isEqualToString:", CFSTR("SSH")) )
  {
LABEL_30:
    objc_release(v13);
    goto LABEL_31;
  }
  v14 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v14, "isEqualToString:", CFSTR("AnyTLS")) )
  {
LABEL_29:
    objc_release(v14);
    goto LABEL_30;
  }
  v15 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v15, "isEqualToString:", CFSTR("Juicity")) )
  {
LABEL_28:
    objc_release(v15);
    goto LABEL_29;
  }
  v16 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v16, "isEqualToString:", CFSTR("HTTP3")) )
  {
LABEL_27:
    objc_release(v16);
    goto LABEL_28;
  }
  v17 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v17, "isEqualToString:", CFSTR("TrustTunnel")) )
  {
LABEL_26:
    objc_release(v17);
    goto LABEL_27;
  }
  v18 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
  if ( -[NSString isEqualToString:](v18, "isEqualToString:", CFSTR("mkcp")) )
  {
LABEL_25:
    objc_release(v18);
    goto LABEL_26;
  }
  v23 = v18;
  v19 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
  if ( -[NSString isEqualToString:](v19, "isEqualToString:", CFSTR("quic")) )
  {
    objc_release(v19);
    v18 = v23;
    goto LABEL_25;
  }
  v21 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
  if ( -[NSString isEqualToString:](v21, "isEqualToString:", CFSTR("xhttp"))
    || -[DLWServer supportsPluginMux](self, "supportsPluginMux") )
  {
    v22 = 1;
  }
  else
  {
    v22 = -[DLWServer supportsHTTP2](self, "supportsHTTP2");
  }
  objc_release(v21);
  objc_release(v19);
  objc_release(v23);
  objc_release(v17);
  objc_release(v16);
  objc_release(v15);
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
  if ( (v22 & 1) == 0 )
  {
    result = 0;
    v20 = 1;
    goto LABEL_35;
  }
LABEL_34:
  v20 = 2;
  result = 1;
LABEL_35:
  *(_DWORD *)&self->support = *(_DWORD *)&self->support & 0xFFFFFFFC | v20;
  return result;
}
