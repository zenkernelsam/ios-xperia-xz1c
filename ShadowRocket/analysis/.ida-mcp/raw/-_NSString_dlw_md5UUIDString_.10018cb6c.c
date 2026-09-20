// -[NSString dlw_md5UUIDString] @ 0x10018cb6c
id __cdecl -[NSString dlw_md5UUIDString](NSString *self, SEL a2)
{
  NSData *v2; // x19
  void *v3; // x0
  const char *v4; // x20
  int v5; // w8
  __int64 v6; // x9
  int v7; // w10
  int v8; // w15
  unsigned __int64 v10; // x16
  _BYTE *v11; // x15
  NSString *v12; // x20
  _BYTE v14[37]; // [xsp+0h] [xbp-60h] BYREF
  unsigned __int8 md[16]; // [xsp+28h] [xbp-38h] BYREF

  v2 = objc_retainAutoreleasedReturnValue(-[NSString dataUsingEncoding:allowLossyConversion:](self, "dataUsingEncoding:allowLossyConversion:", 4, 1));
  v3 = -[NSData bytes](objc_retainAutorelease(v2), "bytes");
  if ( v3 )
    v4 = (const char *)v3;
  else
    v4 = "";
  CC_MD5(v4, (CC_LONG)-[NSData length](v2, "length"), md);
  v5 = 0;
  v6 = 0;
  v7 = 0;
  memset(v14, 0, sizeof(v14));
  do
  {
    v8 = v7 + v5;
    if ( (v6 & 0xD) == 4 || (v6 & 0xD) == 8 )
    {
      v14[v8] = 45;
      v8 = v7 + 2 * v6 + 1;
      ++v7;
    }
    v10 = md[v6];
    v11 = &v14[v8];
    *v11 = a0123456789abcd_1[v10 >> 4];
    v11[1] = a0123456789abcd_1[v10 & 0xF];
    ++v6;
    v5 += 2;
  }
  while ( v6 != 16 );
  v12 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v14));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v12);
}
