// -[DLWServer supportsPluginMux] @ 0x100065b6c
bool __cdecl -[DLWServer supportsPluginMux](DLWServer *self, SEL a2)
{
  NSDictionary *v2; // x23
  id v3; // x24
  bool result; // w0
  NSString *v6; // x20
  NSString *v7; // x21
  NSString *v8; // x22
  unsigned int v9; // w0
  char v10; // w25
  NSDictionary *v11; // x23
  id v12; // x24
  NSString *v13; // x28
  NSDictionary *v14; // x26
  id v15; // x0
  void *v16; // x27
  id v17; // x24
  int v18; // w8
  id v19; // x23
  void *v20; // x0
  NSDictionary *v21; // [xsp+8h] [xbp-98h]
  NSDictionary *v22; // [xsp+10h] [xbp-90h]
  id v23; // [xsp+18h] [xbp-88h]
  NSDictionary *v24; // [xsp+20h] [xbp-80h]
  unsigned __int8 v25; // [xsp+2Ch] [xbp-74h]
  id v26; // [xsp+30h] [xbp-70h]
  NSDictionary *v27; // [xsp+38h] [xbp-68h]

  if ( (*((_BYTE *)&self->support + 3) & 3) != 0 )
    return (*((_BYTE *)&self->support + 3) & 3) == 2;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  if ( -[NSString isEqualToString:](v6, "isEqualToString:", CFSTR("kcptun")) )
    goto LABEL_20;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  if ( -[NSString isEqualToString:](v7, "isEqualToString:", CFSTR("cloak")) )
  {
LABEL_19:
    objc_release(v7);
LABEL_20:
    objc_release(v6);
    goto LABEL_21;
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  v9 = -[NSString isEqualToString:](v8, "isEqualToString:", CFSTR("gost"));
  v10 = v9;
  if ( v9 )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
    v12 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v11, "objectForKeyedSubscript:", CFSTR("route")));
    if ( ((unsigned int)objc_msgSend(v12, "hasPrefix:", CFSTR("m")) & 1) != 0 )
    {
LABEL_17:
      objc_release(v12);
      objc_release(v11);
      goto LABEL_18;
    }
    v26 = v12;
    v27 = v11;
    v2 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
    v3 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v2, "objectForKeyedSubscript:", CFSTR("route")));
    if ( ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("quic")) & 1) != 0 )
    {
LABEL_16:
      objc_release(v3);
      objc_release(v2);
      v12 = v26;
      v11 = v27;
      goto LABEL_17;
    }
  }
  v13 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  if ( !-[NSString isEqualToString:](v13, "isEqualToString:", CFSTR("v2ray-plugin")) )
  {
    objc_release(v13);
    if ( (v10 & 1) != 0 )
    {
      objc_release(v3);
      objc_release(v2);
      objc_release(v26);
      objc_release(v27);
    }
    objc_release(v8);
    objc_release(v7);
    objc_release(v6);
    goto LABEL_27;
  }
  v14 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
  v15 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v14, "objectForKeyedSubscript:", CFSTR("mux")));
  if ( !v15 )
  {
    objc_release(v14);
    objc_release(v13);
    if ( (v10 & 1) == 0 )
    {
LABEL_18:
      objc_release(v8);
      goto LABEL_19;
    }
    goto LABEL_16;
  }
  v16 = v15;
  v23 = v3;
  v24 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
  v17 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v24, "objectForKeyedSubscript:", CFSTR("mux")));
  if ( ((unsigned int)objc_msgSend(v17, "boolValue") & 1) != 0 )
  {
    v25 = 1;
  }
  else
  {
    v21 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
    v22 = v2;
    v19 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v21, "objectForKeyedSubscript:", CFSTR("mode")));
    v25 = (unsigned __int8)objc_msgSend(v19, "isEqualToString:", CFSTR("quic"));
    v20 = v19;
    v2 = v22;
    objc_release(v20);
    objc_release(v21);
  }
  objc_release(v17);
  objc_release(v24);
  objc_release(v16);
  objc_release(v14);
  objc_release(v13);
  if ( (v10 & 1) != 0 )
  {
    objc_release(v23);
    objc_release(v2);
    objc_release(v26);
    objc_release(v27);
  }
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
  if ( (v25 & 1) == 0 )
  {
LABEL_27:
    result = 0;
    v18 = 0x1000000;
    goto LABEL_22;
  }
LABEL_21:
  v18 = 0x2000000;
  result = 1;
LABEL_22:
  *(_DWORD *)&self->support = *(_DWORD *)&self->support & 0xFCFFFFFF | v18;
  return result;
}
