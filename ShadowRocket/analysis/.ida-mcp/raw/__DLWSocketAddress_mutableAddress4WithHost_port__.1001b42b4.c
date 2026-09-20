// +[DLWSocketAddress mutableAddress4WithHost:port:] @ 0x1001b42b4 size=0xb0
id __cdecl +[DLWSocketAddress mutableAddress4WithHost:port:](id a1, SEL a2, id a3, unsigned __int16 a4)
{
  unsigned int v4; // w19
  int v5; // w8
  NSMutableData *v6; // x0
  _QWORD v8[2]; // [xsp+8h] [xbp-28h] BYREF

  v4 = a4;
  v8[0] = 0;
  v8[1] = 0;
  v5 = inet_pton(2, (const char *)objc_msgSend(objc_retainAutorelease(a3), "UTF8String"), (char *)v8 + 4);
  v6 = 0;
  if ( v5 == 1 )
  {
    LOWORD(v8[0]) = 528;
    WORD1(v8[0]) = __rev16(v4);
    v6 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithBytes:length:](&OBJC_CLASS___NSMutableData, "dataWithBytes:length:", v8, 16));
  }
  return objc_autoreleaseReturnValue(v6);
}