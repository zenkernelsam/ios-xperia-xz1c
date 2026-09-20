// -[DLWServer supportsHTTP2] @ 0x10006854c
bool __cdecl -[DLWServer supportsHTTP2](DLWServer *self, SEL a2)
{
  NSDictionary *v2; // x22
  id v3; // x23
  NSDictionary *v4; // x24
  id v5; // x25
  bool result; // w0
  NSString *v8; // x20
  NSDictionary *v9; // x21
  NSString *v10; // x27
  int v11; // w8
  NSString *v12; // x28
  unsigned __int8 v13; // w26

  if ( (unsigned __int16)*(_DWORD *)&self->support >> 14 )
    return (unsigned __int16)*(_DWORD *)&self->support >> 14 == 2;
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v8, "isEqualToString:", CFSTR("HTTP2")) )
    goto LABEL_11;
  v9 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
  if ( v9 )
  {
    v2 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
    v3 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v2, "objectForKeyedSubscript:", CFSTR("mode")));
    if ( ((unsigned int)objc_msgSend(CFSTR("http2"), "isEqualToString:", v3) & 1) != 0 )
    {
LABEL_10:
      objc_release(v3);
      objc_release(v2);
      objc_release(v9);
      goto LABEL_11;
    }
    v4 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
    v5 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v4, "objectForKeyedSubscript:", CFSTR("mode")));
    if ( ((unsigned int)objc_msgSend(CFSTR("grpc"), "isEqualToString:", v5) & 1) != 0 )
    {
LABEL_9:
      objc_release(v5);
      objc_release(v4);
      goto LABEL_10;
    }
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
  if ( ((unsigned int)objc_msgSend(CFSTR("h2"), "isEqualToString:", v10) & 1) != 0 )
  {
    objc_release(v10);
    if ( !v9 )
    {
LABEL_11:
      objc_release(v8);
      goto LABEL_12;
    }
    goto LABEL_9;
  }
  v12 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
  v13 = (unsigned __int8)objc_msgSend(CFSTR("grpc"), "isEqualToString:", v12);
  objc_release(v12);
  objc_release(v10);
  if ( v9 )
  {
    objc_release(v5);
    objc_release(v4);
    objc_release(v3);
    objc_release(v2);
    objc_release(v9);
  }
  objc_release(v8);
  if ( (v13 & 1) == 0 )
  {
    result = 0;
    v11 = 0x4000;
    goto LABEL_13;
  }
LABEL_12:
  v11 = 0x8000;
  result = 1;
LABEL_13:
  *(_DWORD *)&self->support = *(_DWORD *)&self->support & 0xFFFF3FFF | v11;
  return result;
}
