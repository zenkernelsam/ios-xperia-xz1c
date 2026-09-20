// -[DLWServer supportsPluginTLS] @ 0x100067ee0
bool __cdecl -[DLWServer supportsPluginTLS](DLWServer *self, SEL a2)
{
  int v2; // w8
  bool result; // w0
  NSString *v5; // x20
  NSDictionary *v6; // x0
  NSDictionary *v7; // x21
  NSDictionary *v8; // x22
  id v9; // x23
  NSDictionary *v10; // x24
  id v11; // x25
  int v12; // w8
  NSDictionary *v13; // x26
  id v14; // x27
  unsigned __int8 v15; // w28

  v2 = (*(_DWORD *)&self->support >> 8) & 3;
  if ( v2 )
    return v2 == 2;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  if ( -[NSString isEqualToString:](v5, "isEqualToString:", CFSTR("shadow-tls")) )
    goto LABEL_9;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
  if ( !v6 )
  {
    objc_release(v5);
    goto LABEL_12;
  }
  v7 = v6;
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
  v9 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v8, "objectForKeyedSubscript:", CFSTR("mode")));
  if ( ((unsigned int)objc_msgSend(v9, "isEqualToString:", CFSTR("quic")) & 1) == 0 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
    v11 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v10, "objectForKeyedSubscript:", CFSTR("route")));
    if ( ((unsigned int)objc_msgSend(v11, "isEqualToString:", CFSTR("tls")) & 1) != 0 )
    {
      objc_release(v11);
      objc_release(v10);
      goto LABEL_8;
    }
    v13 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
    v14 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v13, "objectForKeyedSubscript:", CFSTR("route")));
    v15 = (unsigned __int8)objc_msgSend(v14, "isEqualToString:", CFSTR("wss"));
    objc_release(v14);
    objc_release(v13);
    objc_release(v11);
    objc_release(v10);
    objc_release(v9);
    objc_release(v8);
    objc_release(v7);
    objc_release(v5);
    if ( (v15 & 1) != 0 )
      goto LABEL_10;
LABEL_12:
    result = 0;
    v12 = 256;
    goto LABEL_13;
  }
LABEL_8:
  objc_release(v9);
  objc_release(v8);
  objc_release(v7);
LABEL_9:
  objc_release(v5);
LABEL_10:
  v12 = 512;
  result = 1;
LABEL_13:
  *(_DWORD *)&self->support = *(_DWORD *)&self->support & 0xFFFFFCFF | v12;
  return result;
}
