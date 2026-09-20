// -[DLWServer hasPluginInsecure] @ 0x100064064
bool __cdecl -[DLWServer hasPluginInsecure](DLWServer *self, SEL a2)
{
  NSDictionary *v3; // x20
  id v4; // x19
  NSDictionary *v5; // x21
  id v6; // x20
  NSDictionary *v7; // x23
  NSString *v8; // x21
  NSDictionary *v9; // x23
  id v10; // x25
  NSString *v11; // x24
  unsigned __int8 v12; // w23
  NSString *v13; // x23
  unsigned int v14; // w25
  id v15; // x23
  NSString *v16; // x0
  NSString *v17; // x23
  unsigned __int8 v18; // w25
  NSString *v19; // x26
  unsigned int v20; // w27
  NSString *v21; // x28
  void *v22; // x0
  NSString *v23; // x0
  NSString *v24; // x22

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", CFSTR("host")));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", CFSTR("address")));
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
  v8 = (NSString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v7, "objectForKeyedSubscript:", CFSTR("peer")));
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
  v10 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v9, "objectForKeyedSubscript:", CFSTR("allowInsecure")));
  v11 = (NSString *)objc_msgSend(v10, "boolValue");
  objc_release(v10);
  objc_release(v9);
  v12 = 0;
  if ( !-[NSString length](v8, "length") && ((unsigned __int8)v11 & 1) == 0 )
  {
    if ( !objc_msgSend(v4, "length") )
      goto LABEL_19;
    v13 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v13, "isEqualToString:", CFSTR("Brook")) )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
      v14 = (unsigned int)objc_msgSend(CFSTR("wss"), "isEqualToString:", v11);
      objc_release(v11);
      objc_release(v13);
      if ( v14 )
      {
        v15 = objc_retainAutoreleasedReturnValue(-[DLWServer obfsHost](self, "obfsHost"));
        if ( objc_msgSend(v15, "length") )
          v16 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWServer obfsHost](self, "obfsHost"));
        else
          v16 = (NSString *)objc_retain(v4);
        v24 = v16;
        objc_release(v8);
        v8 = (NSString *)v15;
        goto LABEL_28;
      }
    }
    else
    {
      objc_release(v13);
    }
    v17 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    v18 = -[NSString isEqualToString:](v17, "isEqualToString:", CFSTR("Vmess"));
    if ( (v18 & 1) == 0 )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
      if ( !-[NSString isEqualToString:](v11, "isEqualToString:", CFSTR("VLESS")) )
        goto LABEL_23;
    }
    v19 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
    if ( ((unsigned int)objc_msgSend(CFSTR("h2"), "isEqualToString:", v19) & 1) != 0 )
    {
      v20 = (unsigned int)objc_msgSend(v4, "isEqualToString:", CFSTR("www.example.com"));
LABEL_15:
      objc_release(v19);
      if ( (v18 & 1) != 0 )
      {
        objc_release(v17);
        if ( !v20 )
          goto LABEL_25;
LABEL_19:
        if ( !objc_msgSend(v6, "length") )
        {
          v23 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
LABEL_27:
          v24 = v23;
LABEL_28:
          objc_release(v8);
          v12 = -[NSString isValidIpAddress](v24, "isValidIpAddress");
          v8 = v24;
          goto LABEL_29;
        }
        v22 = v6;
LABEL_26:
        v23 = objc_retain(v22);
        goto LABEL_27;
      }
      objc_release(v11);
      objc_release(v17);
      if ( (v20 & 1) != 0 )
        goto LABEL_19;
LABEL_25:
      v22 = v4;
      goto LABEL_26;
    }
    v21 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
    if ( ((unsigned int)objc_msgSend(CFSTR("grpc"), "isEqualToString:", v21) & 1) != 0 )
    {
      v20 = (unsigned int)objc_msgSend(v4, "isEqualToString:", CFSTR("www.example.com"));
      objc_release(v21);
      goto LABEL_15;
    }
    objc_release(v21);
    objc_release(v19);
    if ( (v18 & 1) == 0 )
LABEL_23:
      objc_release(v11);
    objc_release(v17);
    goto LABEL_25;
  }
LABEL_29:
  objc_release(v8);
  objc_release(v6);
  objc_release(v4);
  return v12;
}
