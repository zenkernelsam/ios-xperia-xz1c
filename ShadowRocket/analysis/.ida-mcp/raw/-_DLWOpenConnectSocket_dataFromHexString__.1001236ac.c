// -[DLWOpenConnectSocket dataFromHexString:] @ 0x1001236ac
id __cdecl -[DLWOpenConnectSocket dataFromHexString:](DLWOpenConnectSocket *self, SEL a2, id a3)
{
  id v3; // x19
  char *v4; // x22
  unsigned __int64 v5; // x20
  NSMutableData *v6; // x21
  unsigned __int64 v7; // x23
  char *v8; // x22
  unsigned __int64 v10; // [xsp+0h] [xbp-40h] BYREF
  char __str[2]; // [xsp+Dh] [xbp-33h] BYREF
  char v12; // [xsp+Fh] [xbp-31h]

  v3 = objc_retain(a3);
  v4 = (char *)objc_msgSend(objc_retainAutorelease(v3), "UTF8String");
  v5 = (unsigned __int64)objc_msgSend(v3, "length");
  if ( (v5 & 1) != 0 )
  {
    v6 = 0;
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", v5 >> 1));
    v12 = 0;
    if ( v5 )
    {
      v7 = 0;
      v8 = v4 + 1;
      do
      {
        *(_WORD *)__str = *(_WORD *)(v8 - 1);
        v10 = strtoul(__str, 0, 16);
        -[NSMutableData appendBytes:length:](v6, "appendBytes:length:", &v10, 1);
        v7 += 2LL;
        v8 += 2;
      }
      while ( v5 > v7 );
    }
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v6);
}
