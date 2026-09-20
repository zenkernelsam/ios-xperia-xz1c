// -[DLWXHTTPConfig randomHexSessionId] @ 0x100145e90 size=0x114
id __cdecl -[DLWXHTTPConfig randomHexSessionId](DLWXHTTPConfig *self, SEL a2)
{
  __int64 v2; // x8
  _BYTE *v3; // x9
  unsigned __int64 v4; // x11
  void *v5; // x19
  NSString *v6; // x20
  NSUUID *v7; // x21
  char v9; // [xsp+8h] [xbp-58h] BYREF
  _BYTE v10[7]; // [xsp+9h] [xbp-57h] BYREF
  _BYTE __buf[16]; // [xsp+28h] [xbp-38h] BYREF

  arc4random_buf(__buf, 0x10u);
  v2 = 0;
  v3 = v10;
  do
  {
    v4 = (unsigned __int8)__buf[v2];
    *(v3 - 1) = a0123456789abcd_7[v4 >> 4];
    *v3 = a0123456789abcd_7[v4 & 0xF];
    v3 += 2;
    ++v2;
  }
  while ( v2 != 16 );
  v5 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSString), "initWithBytes:length:encoding:", &v9, 32, 1);
  if ( objc_msgSend(v5, "length") )
  {
    v6 = objc_retain(v5);
  }
  else
  {
    v7 = objc_retainAutoreleasedReturnValue(+[NSUUID UUID](&OBJC_CLASS___NSUUID, "UUID"));
    v6 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v7, "UUIDString"));
    objc_release(v7);
  }
  objc_release(v5);
  return objc_autoreleaseReturnValue(v6);
}