// -[NSString dlw_md5String] @ 0x10018c930
id __cdecl -[NSString dlw_md5String](NSString *self, SEL a2)
{
  NSData *v2; // x19
  void *v3; // x0
  const char *v4; // x20
  __int64 v5; // x8
  _BYTE *v6; // x9
  unsigned __int64 v7; // x11
  NSString *v8; // x20
  _OWORD v10[2]; // [xsp+0h] [xbp-60h] BYREF
  char v11; // [xsp+20h] [xbp-40h]
  unsigned __int8 md[16]; // [xsp+28h] [xbp-38h] BYREF

  v2 = objc_retainAutoreleasedReturnValue(-[NSString dataUsingEncoding:allowLossyConversion:](self, "dataUsingEncoding:allowLossyConversion:", 4, 1));
  v3 = -[NSData bytes](objc_retainAutorelease(v2), "bytes");
  if ( v3 )
    v4 = (const char *)v3;
  else
    v4 = "";
  CC_MD5(v4, (CC_LONG)-[NSData length](v2, "length"), md);
  v5 = 0;
  v11 = 0;
  memset(v10, 0, sizeof(v10));
  v6 = (char *)v10 + 1;
  do
  {
    v7 = md[v5];
    *(v6 - 1) = a0123456789abcd_3[v7 >> 4];
    *v6 = a0123456789abcd_3[v7 & 0xF];
    v6 += 2;
    ++v5;
  }
  while ( v5 != 16 );
  v8 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v10));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v8);
}
