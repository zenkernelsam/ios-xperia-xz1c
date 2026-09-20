// -[DLWServer pluginTLSPeerWithAllowInsecure:] @ 0x100062854
id __cdecl -[DLWServer pluginTLSPeerWithAllowInsecure:](DLWServer *self, SEL a2, bool *a3)
{
  NSDictionary *v5; // x20
  id v6; // x19
  NSDictionary *v7; // x21
  id v8; // x20
  NSDictionary *v9; // x24
  NSString *v10; // x21
  id v11; // x25
  NSString *v12; // x23
  unsigned int v13; // w25
  id v14; // x23
  NSString *v15; // x0
  NSString *v16; // x23
  unsigned __int8 v17; // w25
  NSString *v18; // x26
  unsigned int v19; // w27
  NSString *v20; // x28
  void *v21; // x0
  NSString *v22; // x0
  NSString *v23; // x22

  v5 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", CFSTR("host")));
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
  v8 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v7, "objectForKeyedSubscript:", CFSTR("address")));
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
  v10 = (NSString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v9, "objectForKeyedSubscript:", CFSTR("peer")));
  objc_release(v9);
  if ( a3 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
    v11 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v9, "objectForKeyedSubscript:", CFSTR("allowInsecure")));
    *a3 = (unsigned __int8)objc_msgSend(v11, "boolValue");
    objc_release(v11);
    objc_release(v9);
  }
  if ( !-[NSString length](v10, "length") )
  {
    if ( !objc_msgSend(v6, "length") )
      goto LABEL_20;
    v12 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v12, "isEqualToString:", CFSTR("Brook")) )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
      v13 = (unsigned int)objc_msgSend(CFSTR("wss"), "isEqualToString:", v9);
      objc_release(v9);
      objc_release(v12);
      if ( v13 )
      {
        v14 = objc_retainAutoreleasedReturnValue(-[DLWServer obfsHost](self, "obfsHost"));
        if ( objc_msgSend(v14, "length") )
          v15 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWServer obfsHost](self, "obfsHost"));
        else
          v15 = (NSString *)objc_retain(v6);
        v23 = v15;
        objc_release(v10);
        v10 = (NSString *)v14;
        goto LABEL_29;
      }
    }
    else
    {
      objc_release(v12);
    }
    v16 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    v17 = -[NSString isEqualToString:](v16, "isEqualToString:", CFSTR("Vmess"));
    if ( (v17 & 1) == 0 )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
      if ( !(unsigned int)-[NSDictionary isEqualToString:](v9, "isEqualToString:", CFSTR("VLESS")) )
        goto LABEL_24;
    }
    v18 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
    if ( ((unsigned int)objc_msgSend(CFSTR("h2"), "isEqualToString:", v18) & 1) != 0 )
    {
      v19 = (unsigned int)objc_msgSend(v6, "isEqualToString:", CFSTR("www.example.com"));
LABEL_16:
      objc_release(v18);
      if ( (v17 & 1) != 0 )
      {
        objc_release(v16);
        if ( !v19 )
          goto LABEL_26;
LABEL_20:
        if ( !objc_msgSend(v8, "length") )
        {
          v22 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
LABEL_28:
          v23 = v22;
LABEL_29:
          objc_release(v10);
          v10 = v23;
          goto LABEL_30;
        }
        v21 = v8;
LABEL_27:
        v22 = objc_retain(v21);
        goto LABEL_28;
      }
      objc_release(v9);
      objc_release(v16);
      if ( (v19 & 1) != 0 )
        goto LABEL_20;
LABEL_26:
      v21 = v6;
      goto LABEL_27;
    }
    v20 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
    if ( ((unsigned int)objc_msgSend(CFSTR("grpc"), "isEqualToString:", v20) & 1) != 0 )
    {
      v19 = (unsigned int)objc_msgSend(v6, "isEqualToString:", CFSTR("www.example.com"));
      objc_release(v20);
      goto LABEL_16;
    }
    objc_release(v20);
    objc_release(v18);
    if ( (v17 & 1) == 0 )
LABEL_24:
      objc_release(v9);
    objc_release(v16);
    goto LABEL_26;
  }
LABEL_30:
  objc_release(objc_retainAutoreleaseReturnValue(v10));
  objc_release(v8);
  objc_release(v6);
  return v10;
}
