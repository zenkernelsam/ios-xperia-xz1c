// +[DLWSocketAddress address6WithHost:port:] @ 0x1001b405c size=0x170
id __cdecl +[DLWSocketAddress address6WithHost:port:](id a1, SEL a2, id a3, unsigned __int16 a4)
{
  unsigned int v4; // w20
  id v5; // x19
  NSString *v6; // x21
  NSData *v7; // x20
  addrinfo *v8; // x0
  addrinfo *v9; // x8
  NSData *v10; // x20
  _WORD v12[4]; // [xsp+Ch] [xbp-74h] BYREF
  int v13; // [xsp+14h] [xbp-6Ch] BYREF
  addrinfo *v14; // [xsp+28h] [xbp-58h] BYREF
  addrinfo v15; // [xsp+30h] [xbp-50h] BYREF

  v4 = a4;
  v5 = objc_retain(a3);
  memset(&v15.ai_socktype, 0, 40);
  v15.ai_socktype = 1;
  *(_QWORD *)&v15.ai_flags = 0x1E00000600LL;
  if ( getaddrinfo((const char *)objc_msgSend(objc_retainAutorelease(v5), "UTF8String"), 0, &v15, &v14) )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("64:ff9b::%@"), v5));
    inet_pton(30, -[NSString UTF8String](objc_retainAutorelease(v6), "UTF8String"), &v13);
    v12[0] = 7708;
    v12[1] = __rev16(v4);
    v7 = objc_retain(objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v12, 28)));
    objc_release(v6);
  }
  else
  {
    v8 = v14;
    if ( v14 )
    {
      v9 = v14;
      while ( v9->ai_family != 30 )
      {
        v9 = v9->ai_next;
        if ( !v9 )
          goto LABEL_7;
      }
      *(_WORD *)v9->ai_addr->sa_data = __rev16(v4);
      v10 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:"));
      v8 = v14;
    }
    else
    {
LABEL_7:
      v10 = 0;
    }
    freeaddrinfo(v8);
    v7 = objc_retain(v10);
  }
  objc_release(v7);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v7);
}