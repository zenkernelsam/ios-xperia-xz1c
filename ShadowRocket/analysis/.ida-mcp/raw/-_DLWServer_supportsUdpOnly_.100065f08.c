// -[DLWServer supportsUdpOnly] @ 0x100065f08
bool __cdecl -[DLWServer supportsUdpOnly](DLWServer *self, SEL a2)
{
  NSDictionary *v2; // x23
  id v3; // x25
  int v4; // w8
  bool result; // w0
  NSString *v7; // x20
  NSString *v8; // x21
  NSString *v9; // x22
  unsigned int v10; // w0
  char v11; // w24
  NSString *v12; // x26
  NSString *v13; // x27
  NSString *v14; // x28
  int v15; // w8
  NSString *v16; // [xsp+0h] [xbp-70h]
  unsigned __int8 v17; // [xsp+Ch] [xbp-64h]

  v4 = (*(_DWORD *)&self->support >> 26) & 3;
  if ( v4 )
    return v4 == 2;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  if ( -[NSString isEqualToString:](v7, "isEqualToString:", CFSTR("kcptun")) )
    goto LABEL_16;
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
  if ( -[NSString isEqualToString:](v8, "isEqualToString:", CFSTR("quic")) )
  {
LABEL_15:
    objc_release(v8);
LABEL_16:
    objc_release(v7);
    goto LABEL_17;
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  v10 = -[NSString isEqualToString:](v9, "isEqualToString:", CFSTR("v2ray-plugin"));
  v11 = v10;
  if ( v10 )
  {
    v2 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
    v3 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v2, "objectForKeyedSubscript:", CFSTR("mode")));
    if ( ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("quic")) & 1) != 0 )
      goto LABEL_13;
  }
  v12 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString hasPrefix:](v12, "hasPrefix:", CFSTR("Hysteria")) )
  {
LABEL_12:
    objc_release(v12);
    if ( (v11 & 1) == 0 )
    {
LABEL_14:
      objc_release(v9);
      goto LABEL_15;
    }
LABEL_13:
    objc_release(v3);
    objc_release(v2);
    goto LABEL_14;
  }
  v13 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v13, "isEqualToString:", CFSTR("TUIC")) )
  {
LABEL_11:
    objc_release(v13);
    goto LABEL_12;
  }
  v14 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v14, "isEqualToString:", CFSTR("Juicity")) )
  {
    objc_release(v14);
    goto LABEL_11;
  }
  v16 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  v17 = -[NSString isEqualToString:](v16, "isEqualToString:", CFSTR("WireGuard"));
  objc_release(v16);
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  if ( (v11 & 1) != 0 )
  {
    objc_release(v3);
    objc_release(v2);
  }
  objc_release(v9);
  objc_release(v8);
  objc_release(v7);
  if ( (v17 & 1) == 0 )
  {
    result = 0;
    v15 = 0x4000000;
    goto LABEL_18;
  }
LABEL_17:
  v15 = 0x8000000;
  result = 1;
LABEL_18:
  *(_DWORD *)&self->support = *(_DWORD *)&self->support & 0xF3FFFFFF | v15;
  return result;
}
