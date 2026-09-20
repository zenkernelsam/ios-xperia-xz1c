// -[DLWServer isSingleQuic] @ 0x10006654c
bool __cdecl -[DLWServer isSingleQuic](DLWServer *self, SEL a2)
{
  int v2; // w8
  bool result; // w0
  NSString *v5; // x20
  int v6; // w8
  NSString *v7; // x21
  NSDictionary *v8; // x22
  id v9; // x23
  unsigned int v10; // w24

  v2 = (*(_DWORD *)&self->support >> 18) & 3;
  if ( v2 )
    return v2 == 2;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
  if ( !-[NSString isEqualToString:](v5, "isEqualToString:", CFSTR("quic")) )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
    if ( -[NSString isEqualToString:](v7, "isEqualToString:", CFSTR("v2ray-plugin")) )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
      v9 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v8, "objectForKeyedSubscript:", CFSTR("mode")));
      v10 = (unsigned int)objc_msgSend(v9, "isEqualToString:", CFSTR("quic"));
      objc_release(v9);
      objc_release(v8);
      objc_release(v7);
      objc_release(v5);
      if ( v10 )
        goto LABEL_5;
    }
    else
    {
      objc_release(v7);
      objc_release(v5);
    }
    result = 0;
    v6 = 0x40000;
    goto LABEL_11;
  }
  objc_release(v5);
LABEL_5:
  v6 = 0x80000;
  result = 1;
LABEL_11:
  *(_DWORD *)&self->support = *(_DWORD *)&self->support & 0xFFF3FFFF | v6;
  return result;
}
