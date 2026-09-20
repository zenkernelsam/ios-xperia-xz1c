// -[DLWServer supportsUdp] @ 0x1000669cc
bool __cdecl -[DLWServer supportsUdp](DLWServer *self, SEL a2)
{
  NSString *v3; // x19
  unsigned __int8 v4; // w28
  NSString *v5; // x20
  NSString *v6; // x21
  NSString *v7; // x22
  NSString *v8; // x23
  NSString *v9; // x24
  NSString *v10; // x25
  NSString *v11; // x26
  NSString *v12; // x27
  NSString *v14; // [xsp+0h] [xbp-C0h]
  NSString *v15; // [xsp+8h] [xbp-B8h]
  unsigned int v16; // [xsp+14h] [xbp-ACh]
  NSString *v17; // [xsp+18h] [xbp-A8h]
  NSString *v18; // [xsp+20h] [xbp-A0h]
  NSString *v19; // [xsp+28h] [xbp-98h]
  NSString *v20; // [xsp+30h] [xbp-90h]
  NSString *v21; // [xsp+38h] [xbp-88h]
  NSString *v22; // [xsp+40h] [xbp-80h]
  NSString *v23; // [xsp+48h] [xbp-78h]
  NSString *v24; // [xsp+50h] [xbp-70h]
  NSString *v25; // [xsp+58h] [xbp-68h]
  NSString *v26; // [xsp+60h] [xbp-60h]
  NSString *v27; // [xsp+68h] [xbp-58h]

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( !-[NSString isEqualToString:](v3, "isEqualToString:", CFSTR("Shadowsocks")) )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v5, "isEqualToString:", CFSTR("ShadowsocksR")) )
    {
      v4 = 1;
LABEL_62:
      objc_release(v5);
      goto LABEL_63;
    }
    v6 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v6, "isEqualToString:", CFSTR("Vmess")) )
    {
      v4 = 1;
LABEL_61:
      objc_release(v6);
      goto LABEL_62;
    }
    v7 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v7, "isEqualToString:", CFSTR("VLESS")) )
    {
      v4 = 1;
LABEL_60:
      objc_release(v7);
      goto LABEL_61;
    }
    v8 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v8, "isEqualToString:", CFSTR("Socks5")) )
    {
      v4 = 1;
LABEL_59:
      objc_release(v8);
      goto LABEL_60;
    }
    v9 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v9, "isEqualToString:", CFSTR("SSocks5")) )
    {
      v4 = 1;
LABEL_58:
      objc_release(v9);
      goto LABEL_59;
    }
    v10 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v10, "isEqualToString:", CFSTR("Brook")) )
    {
      v4 = 1;
LABEL_57:
      objc_release(v10);
      goto LABEL_58;
    }
    v11 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v11, "isEqualToString:", CFSTR("Trojan")) )
    {
      v4 = 1;
LABEL_56:
      objc_release(v11);
      goto LABEL_57;
    }
    v12 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString hasPrefix:](v12, "hasPrefix:", CFSTR("Hysteria")) )
    {
      v4 = 1;
LABEL_55:
      objc_release(v12);
      goto LABEL_56;
    }
    v27 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v27, "isEqualToString:", CFSTR("AnyTLS")) )
    {
      v4 = 1;
LABEL_54:
      objc_release(v27);
      goto LABEL_55;
    }
    v26 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v26, "isEqualToString:", CFSTR("Sudoku")) )
    {
      v4 = 1;
LABEL_53:
      objc_release(v26);
      goto LABEL_54;
    }
    v25 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v25, "isEqualToString:", CFSTR("TUIC")) )
    {
      v4 = 1;
LABEL_52:
      objc_release(v25);
      goto LABEL_53;
    }
    v24 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v24, "isEqualToString:", CFSTR("Mieru")) )
    {
      v4 = 1;
LABEL_51:
      objc_release(v24);
      goto LABEL_52;
    }
    v23 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v23, "isEqualToString:", CFSTR("Juicity")) )
    {
      v4 = 1;
LABEL_50:
      objc_release(v23);
      goto LABEL_51;
    }
    v22 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v22, "isEqualToString:", CFSTR("WireGuard")) )
    {
      v4 = 1;
LABEL_49:
      objc_release(v22);
      goto LABEL_50;
    }
    v21 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v21, "isEqualToString:", CFSTR("OpenConnect")) )
    {
      v4 = 1;
LABEL_48:
      objc_release(v21);
      goto LABEL_49;
    }
    v20 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v20, "isEqualToString:", CFSTR("TrustTunnel")) )
    {
      v4 = 1;
LABEL_47:
      objc_release(v20);
      goto LABEL_48;
    }
    v19 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v19, "isEqualToString:", CFSTR("MASQUE")) )
    {
      v4 = 1;
LABEL_46:
      objc_release(v19);
      goto LABEL_47;
    }
    v18 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v18, "isEqualToString:", CFSTR("SSH")) )
    {
      v4 = 1;
LABEL_45:
      objc_release(v18);
      goto LABEL_46;
    }
    v17 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    v16 = -[NSString isEqualToString:](v17, "isEqualToString:", CFSTR("Snell"));
    if ( v16
      && (v14 = objc_retainAutoreleasedReturnValue(-[DLWServer proto](self, "proto")),
          -[NSString intValue](v14, "intValue") > 2) )
    {
      v4 = 1;
    }
    else
    {
      v15 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
      v4 = -[NSString isEqualToString:](v15, "isEqualToString:", CFSTR("Relay"));
      objc_release(v15);
      if ( !v16 )
      {
LABEL_44:
        objc_release(v17);
        goto LABEL_45;
      }
    }
    objc_release(v14);
    goto LABEL_44;
  }
  v4 = 1;
LABEL_63:
  objc_release(v3);
  return v4;
}
