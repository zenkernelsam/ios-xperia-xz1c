// -[DLWServer supportsSelfTLS] @ 0x1000680c4
bool __cdecl -[DLWServer supportsSelfTLS](DLWServer *self, SEL a2)
{
  int v2; // w8
  bool result; // w0
  NSString *v5; // x20
  NSString *v6; // x21
  NSString *v7; // x22
  NSString *v8; // x23
  NSString *v9; // x24
  NSString *v10; // x25
  NSString *v11; // x26
  NSString *v12; // x27
  NSString *v13; // x28
  NSString *v14; // x28
  int v15; // w8
  NSString *v16; // x28
  NSString *v17; // [xsp+0h] [xbp-90h]
  NSString *v18; // [xsp+8h] [xbp-88h]
  unsigned __int8 v19; // [xsp+14h] [xbp-7Ch]
  NSString *v20; // [xsp+18h] [xbp-78h]
  NSString *v21; // [xsp+20h] [xbp-70h]
  NSString *v22; // [xsp+28h] [xbp-68h]

  v2 = (*(_DWORD *)&self->support >> 10) & 3;
  if ( v2 )
    return v2 == 2;
  if ( -[DLWServer tls](self, "tls") )
    goto LABEL_24;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
  if ( -[NSString isEqualToString:](v5, "isEqualToString:", CFSTR("quic")) )
    goto LABEL_23;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
  if ( -[NSString isEqualToString:](v6, "isEqualToString:", CFSTR("wss")) )
  {
LABEL_22:
    objc_release(v6);
LABEL_23:
    objc_release(v5);
    goto LABEL_24;
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
  if ( -[NSString isEqualToString:](v7, "isEqualToString:", CFSTR("ssl")) )
  {
LABEL_21:
    objc_release(v7);
    goto LABEL_22;
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v8, "isEqualToString:", CFSTR("HTTP2")) )
  {
LABEL_20:
    objc_release(v8);
    goto LABEL_21;
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v9, "isEqualToString:", CFSTR("HTTPS")) )
  {
LABEL_19:
    objc_release(v9);
    goto LABEL_20;
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v10, "isEqualToString:", CFSTR("SSocks5")) )
  {
LABEL_18:
    objc_release(v10);
    goto LABEL_19;
  }
  v11 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v11, "isEqualToString:", CFSTR("Hysteria")) )
  {
LABEL_17:
    objc_release(v11);
    goto LABEL_18;
  }
  v12 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v12, "isEqualToString:", CFSTR("Hysteria2")) )
  {
LABEL_16:
    objc_release(v12);
    goto LABEL_17;
  }
  v13 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v13, "isEqualToString:", CFSTR("TUIC")) )
  {
LABEL_15:
    objc_release(v13);
    goto LABEL_16;
  }
  v22 = v13;
  v14 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v14, "isEqualToString:", CFSTR("Juicity")) )
  {
    objc_release(v14);
    v13 = v22;
    goto LABEL_15;
  }
  v21 = v14;
  v20 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v20, "isEqualToString:", CFSTR("AnyTLS")) )
  {
    v19 = 1;
  }
  else
  {
    v16 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v16, "isEqualToString:", CFSTR("OpenConnect")) )
    {
      v19 = 1;
    }
    else
    {
      v18 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
      if ( -[NSString isEqualToString:](v18, "isEqualToString:", CFSTR("TrustTunnel")) )
      {
        v19 = 1;
      }
      else
      {
        v17 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
        v19 = -[NSString isEqualToString:](v17, "isEqualToString:", CFSTR("Trojan"));
        objc_release(v17);
      }
      objc_release(v18);
    }
    objc_release(v16);
  }
  objc_release(v20);
  objc_release(v21);
  objc_release(v22);
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
  objc_release(v5);
  if ( (v19 & 1) == 0 )
  {
    result = 0;
    v15 = 1024;
    goto LABEL_25;
  }
LABEL_24:
  v15 = 2048;
  result = 1;
LABEL_25:
  *(_DWORD *)&self->support = *(_DWORD *)&self->support & 0xFFFFF3FF | v15;
  return result;
}
