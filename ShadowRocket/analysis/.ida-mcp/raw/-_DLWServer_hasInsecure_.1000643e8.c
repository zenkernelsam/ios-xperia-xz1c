// -[DLWServer hasInsecure] @ 0x1000643e8
bool __cdecl -[DLWServer hasInsecure](DLWServer *self, SEL a2)
{
  NSString *v3; // x20
  unsigned __int8 v4; // w21
  NSString *v5; // x20
  unsigned int v6; // w21
  bool v7; // w22
  NSString *v8; // x21
  unsigned __int8 v9; // w22
  NSString *v10; // x21
  NSString *v11; // x22
  unsigned int v12; // w23
  NSString *v13; // x21
  unsigned __int8 v14; // w22
  NSString *v15; // x21
  NSString *v16; // x21
  NSString *v17; // x22
  unsigned __int8 v18; // w23
  NSDictionary *v19; // x21
  id v20; // x22
  NSDictionary *v21; // x23
  id v22; // x24
  unsigned int v23; // w25
  NSDictionary *v24; // x22
  NSDictionary *v25; // x22
  NSString *v26; // x20
  NSString *v27; // x21
  unsigned int v28; // w22
  NSUInteger v29; // x22
  NSString *v30; // x19
  unsigned __int8 v31; // w22
  NSDictionary *v32; // x22
  NSString *v33; // x20
  unsigned int v34; // w22
  NSString *v35; // x20
  NSDictionary *v36; // x20
  id v37; // x22
  unsigned __int8 v38; // w23

  if ( -[DLWServer supportsPluginTLS](self, "supportsPluginTLS") )
    return -[DLWServer hasPluginInsecure](self, "hasPluginInsecure");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer hpkp](self, "hpkp"));
  if ( !-[NSString length](v3, "length") )
  {
    v4 = -[DLWServer supportsSelfTLS](self, "supportsSelfTLS");
    objc_release(v3);
    if ( (v4 & 1) == 0 )
      return 0;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](self, "peer"));
    v6 = -[DLWServer allowInsecure](self, "allowInsecure");
    v7 = 0;
    if ( -[NSString length](v5, "length") || v6 )
      goto LABEL_33;
    v8 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    v9 = -[NSString isEqualToString:](v8, "isEqualToString:", CFSTR("Trojan"));
    objc_release(v8);
    if ( (v9 & 1) != 0 )
      goto LABEL_27;
    v10 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v10, "isEqualToString:", CFSTR("Vmess")) )
    {
      objc_release(v10);
    }
    else
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
      v12 = -[NSString isEqualToString:](v11, "isEqualToString:", CFSTR("VLESS"));
      objc_release(v11);
      objc_release(v10);
      if ( !v12 )
      {
        v16 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
        if ( -[NSString isEqualToString:](v16, "isEqualToString:", CFSTR("Brook")) )
        {
          v17 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
          v18 = (unsigned __int8)objc_msgSend(CFSTR("wss"), "isEqualToString:", v17);
          objc_release(v17);
          objc_release(v16);
          if ( (v18 & 1) != 0 )
            goto LABEL_27;
        }
        else
        {
          objc_release(v16);
        }
        v19 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
        v20 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v19, "objectForKeyedSubscript:", CFSTR("mode")));
        if ( (unsigned int)objc_msgSend(v20, "isEqualToString:", CFSTR("quic")) )
        {
          objc_release(v20);
          objc_release(v19);
        }
        else
        {
          v21 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
          v22 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v21, "objectForKeyedSubscript:", CFSTR("route")));
          v23 = (unsigned int)objc_msgSend(v22, "isEqualToString:", CFSTR("tls"));
          objc_release(v22);
          objc_release(v21);
          objc_release(v20);
          objc_release(v19);
          if ( !v23 )
          {
            v27 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
            v28 = -[NSString isEqualToString:](v27, "isEqualToString:", CFSTR("Shadowsocks"));
            objc_release(v27);
            if ( !v28 )
              goto LABEL_15;
            goto LABEL_27;
          }
        }
        v24 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
        v15 = (NSString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v24, "objectForKeyedSubscript:", CFSTR("peer")));
        objc_release(v5);
        objc_release(v24);
        if ( !-[NSString length](v15, "length") )
        {
          v25 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
          v26 = (NSString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v25, "objectForKeyedSubscript:", CFSTR("host")));
          objc_release(v15);
          objc_release(v25);
          if ( -[NSString length](v26, "length") )
          {
            v15 = v26;
          }
          else
          {
            v32 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
            v15 = (NSString *)objc_retainAutoreleasedReturnValue(
                                -[NSDictionary objectForKeyedSubscript:](
                                  v32,
                                  "objectForKeyedSubscript:",
                                  CFSTR("address")));
            objc_release(v26);
            objc_release(v32);
          }
        }
        if ( !-[NSString length](v15, "length") )
        {
          v33 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
          v34 = -[NSString isEqualToString:](v33, "isEqualToString:", CFSTR("Shadowsocks"));
          objc_release(v33);
          if ( v34 )
          {
            v35 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWServer obfsHost](self, "obfsHost"));
            objc_release(v15);
            v15 = v35;
          }
        }
        v36 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
        v37 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v36, "objectForKeyedSubscript:", CFSTR("allowInsecure")));
        v38 = (unsigned __int8)objc_msgSend(v37, "boolValue");
        objc_release(v37);
        objc_release(v36);
        if ( (v38 & 1) != 0 )
          goto LABEL_37;
        goto LABEL_28;
      }
    }
    v13 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
    v14 = -[NSString isEqualToString:](v13, "isEqualToString:", CFSTR("mkcp"));
    objc_release(v13);
    if ( (v14 & 1) != 0 )
    {
LABEL_15:
      v15 = v5;
LABEL_28:
      v29 = -[NSString length](v15, "length");
      v5 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
      if ( v29 )
      {
        if ( -[NSString isEqualToString:](v15, "isEqualToString:", v5) )
        {
          objc_release(v5);
LABEL_37:
          v7 = 0;
          goto LABEL_38;
        }
        v30 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
        v31 = -[NSString isValidIpAddress](v30, "isValidIpAddress");
        objc_release(v30);
        objc_release(v5);
        if ( (v31 & 1) != 0 )
          goto LABEL_37;
        v7 = 1;
LABEL_38:
        objc_release(v15);
        return v7;
      }
      objc_release(v15);
      if ( !-[NSString isValidIpAddress](v5, "isValidIpAddress") )
      {
        v15 = v5;
        goto LABEL_37;
      }
      v7 = 1;
LABEL_33:
      v15 = v5;
      goto LABEL_38;
    }
LABEL_27:
    v15 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWServer obfsHost](self, "obfsHost"));
    objc_release(v5);
    goto LABEL_28;
  }
  objc_release(v3);
  return 0;
}
