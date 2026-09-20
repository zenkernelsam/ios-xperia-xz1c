// -[DLWServer supportsWebsocketTLS:] @ 0x100067354
bool __cdecl -[DLWServer supportsWebsocketTLS:](DLWServer *self, SEL a2, bool *a3)
{
  NSString *v5; // x20
  unsigned int v6; // w22
  NSDictionary *v7; // x21
  id v8; // x20
  unsigned __int8 v9; // w0
  unsigned int v10; // w22
  NSString *v11; // x20
  NSDictionary *v12; // x22
  NSDictionary *v13; // x23
  id v14; // x0
  void *v15; // x24
  NSDictionary *v16; // x25
  id v17; // x26
  unsigned __int8 v18; // w27
  id v19; // x21

  *a3 = 0;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  v6 = -[NSString isEqualToString:](v5, "isEqualToString:", CFSTR("gost"));
  objc_release(v5);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
    v8 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v7, "objectForKeyedSubscript:", CFSTR("route")));
    objc_release(v7);
    v9 = (unsigned __int8)objc_msgSend(v8, "isEqualToString:", CFSTR("wss"));
    *a3 = v9;
    if ( (v9 & 1) != 0 )
      LOBYTE(v10) = 1;
    else
      LOBYTE(v10) = (unsigned __int8)objc_msgSend(v8, "isEqualToString:", CFSTR("ws"));
    goto LABEL_12;
  }
  v11 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  v10 = -[NSString isEqualToString:](v11, "isEqualToString:", CFSTR("v2ray-plugin"));
  objc_release(v11);
  if ( v10 )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
    v8 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v12, "objectForKeyedSubscript:", CFSTR("mode")));
    objc_release(v12);
    if ( (unsigned int)objc_msgSend(v8, "isEqualToString:", CFSTR("websocket")) )
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
      v14 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v13, "objectForKeyedSubscript:", CFSTR("mux")));
      LOBYTE(v10) = v14 != 0;
      if ( v14 )
      {
        v15 = v14;
        v16 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
        v17 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v16, "objectForKeyedSubscript:", CFSTR("mux")));
        v18 = (unsigned __int8)objc_msgSend(v17, "boolValue");
        objc_release(v17);
        objc_release(v16);
        objc_release(v15);
        objc_release(v13);
        if ( (v18 & 1) != 0 )
          goto LABEL_8;
        v13 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
        v19 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v13, "objectForKeyedSubscript:", CFSTR("tls")));
        *a3 = (unsigned __int8)objc_msgSend(v19, "boolValue");
        objc_release(v19);
      }
      objc_release(v13);
      goto LABEL_12;
    }
LABEL_8:
    LOBYTE(v10) = 0;
LABEL_12:
    objc_release(v8);
  }
  return v10;
}
