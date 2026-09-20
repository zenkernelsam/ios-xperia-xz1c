// +[DLWSocketAddress mutableAddress6WithHost:port:] @ 0x1001b4364 size=0xf0
id __cdecl +[DLWSocketAddress mutableAddress6WithHost:port:](id a1, SEL a2, id a3, unsigned __int16 a4)
{
  unsigned int v4; // w20
  __int64 *v5; // x19
  int v6; // w8
  NSMutableData *v7; // x0
  int *v8; // x8
  __int64 v9; // x3
  __int64 v11; // [xsp+0h] [xbp-40h] BYREF
  __int64 v12; // [xsp+8h] [xbp-38h] BYREF
  __int64 v13; // [xsp+10h] [xbp-30h]
  int v14; // [xsp+18h] [xbp-28h] BYREF

  v4 = a4;
  v11 = 0;
  v12 = 0;
  v14 = 0;
  v13 = 0;
  v5 = &v12;
  v6 = inet_pton(30, (const char *)objc_msgSend(objc_retainAutorelease(a3), "UTF8String"), &v12);
  v7 = 0;
  if ( v6 == 1 )
  {
    if ( v12 ^ 0x120 | (unsigned __int16)v13 )
    {
      v8 = &v14;
      LOWORD(v11) = 7708;
      WORD1(v11) = __rev16(v4);
      v5 = (__int64 *)((char *)&v11 + 4);
      v9 = 28;
    }
    else
    {
      v8 = (int *)&v12 + 1;
      LOWORD(v11) = 528;
      WORD1(v11) = WORD1(v13);
      HIDWORD(v11) = HIDWORD(v13);
      LODWORD(v13) = 1;
      v9 = 20;
    }
    *(_DWORD *)v5 = 0;
    *v8 = 0;
    v7 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithBytes:length:](&OBJC_CLASS___NSMutableData, "dataWithBytes:length:", &v11, v9));
  }
  return objc_autoreleaseReturnValue(v7);
}