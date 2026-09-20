// -[DLWServer tlsPeerWithAllowInsecure:] @ 0x100062398
id __cdecl -[DLWServer tlsPeerWithAllowInsecure:](DLWServer *self, SEL a2, bool *a3)
{
  NSString *v5; // x20
  unsigned int v6; // w0
  NSString *v7; // x22
  unsigned int v8; // w23
  NSString *v9; // x21
  NSString *v10; // x22
  NSString *v11; // x23
  unsigned int v12; // w24
  NSString *v13; // x21
  NSString *v14; // x22
  unsigned __int8 v15; // w23
  NSString *v16; // x22
  NSString *v17; // x23
  unsigned int v18; // w24
  NSDictionary *v19; // x22
  id v20; // x23
  NSDictionary *v21; // x24
  id v22; // x25
  unsigned int v23; // w26
  NSDictionary *v24; // x23
  id v25; // x22
  NSDictionary *v26; // x23
  id v27; // x20
  NSString *v28; // x21
  unsigned int v29; // w22
  NSDictionary *v30; // x23
  NSString *v31; // x20
  unsigned int v32; // w23
  NSDictionary *v33; // x23
  id v34; // x24
  unsigned __int8 v35; // w22
  NSString *v36; // x19

  v5 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](self, "peer"));
  v6 = -[DLWServer allowInsecure](self, "allowInsecure");
  if ( a3 )
    *a3 = v6 != 0;
  if ( -[NSString length](v5, "length") )
    goto LABEL_33;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  v8 = -[NSString isEqualToString:](v7, "isEqualToString:", CFSTR("Trojan"));
  objc_release(v7);
  if ( v8 )
    goto LABEL_5;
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
        v18 = (unsigned int)objc_msgSend(CFSTR("wss"), "isEqualToString:", v17);
        objc_release(v17);
        objc_release(v16);
        if ( v18 )
          goto LABEL_5;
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
          v28 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
          v29 = -[NSString isEqualToString:](v28, "isEqualToString:", CFSTR("Shadowsocks"));
          objc_release(v28);
          if ( !v29 )
            goto LABEL_32;
LABEL_5:
          v9 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWServer obfsHost](self, "obfsHost"));
          objc_release(v5);
          v5 = v9;
          goto LABEL_32;
        }
      }
      v24 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
      v25 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v24, "objectForKeyedSubscript:", CFSTR("peer")));
      objc_release(v5);
      objc_release(v24);
      if ( !objc_msgSend(v25, "length") )
      {
        v26 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
        v27 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v26, "objectForKeyedSubscript:", CFSTR("host")));
        objc_release(v25);
        objc_release(v26);
        if ( objc_msgSend(v27, "length") )
        {
          v25 = v27;
        }
        else
        {
          v30 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
          v25 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v30, "objectForKeyedSubscript:", CFSTR("address")));
          objc_release(v27);
          objc_release(v30);
        }
      }
      if ( objc_msgSend(v25, "length")
        || (v31 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type")),
            v32 = -[NSString isEqualToString:](v31, "isEqualToString:", CFSTR("Shadowsocks")),
            objc_release(v31),
            !v32) )
      {
        v5 = (NSString *)v25;
      }
      else
      {
        v5 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWServer obfsHost](self, "obfsHost"));
        objc_release(v25);
      }
      v33 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
      v34 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v33, "objectForKeyedSubscript:", CFSTR("allowInsecure")));
      v35 = (unsigned __int8)objc_msgSend(v34, "boolValue");
      objc_release(v34);
      objc_release(v33);
      if ( a3 )
        *a3 = v35;
      goto LABEL_32;
    }
  }
  v13 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
  if ( -[NSString isEqualToString:](v13, "isEqualToString:", CFSTR("h2")) )
  {
    objc_release(v13);
    goto LABEL_32;
  }
  v14 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
  v15 = -[NSString isEqualToString:](v14, "isEqualToString:", CFSTR("mkcp"));
  objc_release(v14);
  objc_release(v13);
  if ( (v15 & 1) == 0 )
    goto LABEL_5;
LABEL_32:
  if ( !-[NSString length](v5, "length") )
  {
    v36 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
    goto LABEL_34;
  }
LABEL_33:
  v36 = objc_retain(v5);
  v5 = v36;
LABEL_34:
  objc_release(v5);
  return objc_autoreleaseReturnValue(v36);
}
