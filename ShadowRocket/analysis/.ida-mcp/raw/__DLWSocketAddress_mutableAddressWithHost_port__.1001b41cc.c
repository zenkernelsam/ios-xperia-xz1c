// +[DLWSocketAddress mutableAddressWithHost:port:] @ 0x1001b41cc size=0xe8
// local variable allocation has failed, the output may be wrong!
id __cdecl +[DLWSocketAddress mutableAddressWithHost:port:](id a1, SEL a2, id a3, unsigned __int16 a4)
{
  __int64 v4; // x20
  id v6; // x19
  NSMutableData *v7; // x0
  NSMutableData *v8; // x20
  _QWORD v10[2]; // [xsp+8h] [xbp-38h] BYREF

  v4 = a4;
  v6 = objc_retain(a3);
  v10[0] = 0;
  v10[1] = 0;
  if ( inet_pton(2, (const char *)objc_msgSend(objc_retainAutorelease(v6), "UTF8String"), (char *)v10 + 4) == 1 )
  {
    LOWORD(v10[0]) = 528;
    WORD1(v10[0]) = __rev16(v4);
    v7 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithBytes:length:](&OBJC_CLASS___NSMutableData, "dataWithBytes:length:", v10, 16));
  }
  else
  {
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "mutableAddress6WithHost:port:", v6, v4));
  }
  v8 = v7;
  objc_release(v6);
  return objc_autoreleaseReturnValue(v8);
}