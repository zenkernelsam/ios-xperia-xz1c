// -[NSString dlw_md5TitleString] @ 0x10018ca40
id __cdecl -[NSString dlw_md5TitleString](NSString *self, SEL a2)
{
  NSString *v2; // x20
  NSData *v3; // x19
  const char *v4; // x0
  const char *v5; // x20
  __int64 v6; // x8
  _BYTE *v7; // x9
  unsigned __int64 v8; // x11
  NSString *v9; // x20
  _OWORD v11[2]; // [xsp+0h] [xbp-60h] BYREF
  char v12; // [xsp+20h] [xbp-40h]
  unsigned __int8 md[16]; // [xsp+28h] [xbp-38h] BYREF

  v2 = objc_retainAutoreleasedReturnValue(-[NSString lowercaseString](self, "lowercaseString"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSString dataUsingEncoding:allowLossyConversion:](v2, "dataUsingEncoding:allowLossyConversion:", 4, 1));
  objc_release(v2);
  v4 = -[NSData bytes](objc_retainAutorelease(v3), "bytes");
  if ( v4 )
    v5 = v4;
  else
    v5 = "";
  CC_MD5(v5, (CC_LONG)-[NSData length](v3, "length"), md);
  v6 = 0;
  v12 = 0;
  memset(v11, 0, sizeof(v11));
  v7 = (char *)v11 + 1;
  do
  {
    v8 = md[v6];
    *(v7 - 1) = a0123456789abcd_1[v8 >> 4];
    *v7 = a0123456789abcd_1[v8 & 0xF];
    v7 += 2;
    ++v6;
  }
  while ( v6 != 16 );
  v9 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v11));
  objc_release(v3);
  return objc_autoreleaseReturnValue(v9);
}
