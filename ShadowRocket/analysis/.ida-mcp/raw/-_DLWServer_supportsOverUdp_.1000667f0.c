// -[DLWServer supportsOverUdp] @ 0x1000667f0
bool __cdecl -[DLWServer supportsOverUdp](DLWServer *self, SEL a2)
{
  int v2; // w8
  bool result; // w0
  NSString *v5; // x20
  NSString *v6; // x21
  int v7; // w8
  NSString *v8; // x22
  NSString *v9; // x23
  unsigned __int8 v10; // w24

  v2 = (*(_DWORD *)&self->support >> 22) & 3;
  if ( v2 )
    return v2 == 2;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( !-[NSString isEqualToString:](v5, "isEqualToString:", CFSTR("Shadowsocks")) )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( !-[NSString isEqualToString:](v6, "isEqualToString:", CFSTR("ShadowsocksR")) )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
      if ( -[NSString isEqualToString:](v8, "isEqualToString:", CFSTR("Brook")) )
      {
        v9 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
        v10 = -[NSString hasPrefix:](v9, "hasPrefix:", CFSTR("ws"));
        objc_release(v9);
        objc_release(v8);
        objc_release(v6);
        objc_release(v5);
        if ( (v10 & 1) == 0 )
          goto LABEL_7;
      }
      else
      {
        objc_release(v8);
        objc_release(v6);
        objc_release(v5);
      }
      result = 0;
      v7 = 0x400000;
      goto LABEL_8;
    }
    objc_release(v6);
  }
  objc_release(v5);
LABEL_7:
  v7 = 0x800000;
  result = 1;
LABEL_8:
  *(_DWORD *)&self->support = *(_DWORD *)&self->support & 0xFF3FFFFF | v7;
  return result;
}
