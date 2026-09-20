// -[GCDAsyncUdpSocket convertNumericHost:port:intoAddress4:address6:] @ 0x100225254
// local variable allocation has failed, the output may be wrong!
void __cdecl -[GCDAsyncUdpSocket convertNumericHost:port:intoAddress4:address6:](
        GCDAsyncUdpSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        id *a5,
        id *a6)
{
  __int64 v8; // x22
  id v9; // x19
  NSString *v10; // x22
  NSData *v11; // x24
  NSData *v12; // x23
  addrinfo *v13; // x25
  addrinfo *v14; // x0
  NSData *v15; // x0
  NSData *v16; // x0
  addrinfo *v17; // [xsp+8h] [xbp-78h] BYREF
  addrinfo v18; // [xsp+10h] [xbp-70h] BYREF

  v8 = a4;
  v9 = objc_retain(a3);
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%hu"), v8));
    v18.ai_family = 0;
    memset(&v18.ai_addrlen, 0, 32);
    *(_QWORD *)&v18.ai_socktype = 0x1100000002LL;
    v18.ai_flags = 4;
    if ( getaddrinfo(
           (const char *)objc_msgSend(objc_retainAutorelease(v9), "UTF8String"),
           -[NSString UTF8String](objc_retainAutorelease(v10), "UTF8String"),
           &v18,
           &v17) )
    {
      v11 = 0;
      v12 = 0;
    }
    else
    {
      v13 = v17;
      if ( v17 )
      {
        v12 = 0;
        v11 = 0;
        do
        {
          if ( v12 || v13->ai_family != 2 )
          {
            if ( !v11 )
            {
              if ( v13->ai_family == 30 )
                v11 = objc_retainAutoreleasedReturnValue(
                        +[NSData dataWithBytes:length:](
                          &OBJC_CLASS___NSData,
                          "dataWithBytes:length:",
                          v13->ai_addr,
                          v13->ai_addrlen));
              else
                v11 = 0;
            }
          }
          else
          {
            v12 = objc_retainAutoreleasedReturnValue(
                    +[NSData dataWithBytes:length:](
                      &OBJC_CLASS___NSData,
                      "dataWithBytes:length:",
                      v13->ai_addr,
                      v13->ai_addrlen));
          }
          v13 = v13->ai_next;
        }
        while ( v13 );
        v14 = v17;
      }
      else
      {
        v14 = 0;
        v11 = 0;
        v12 = 0;
      }
      freeaddrinfo(v14);
    }
    objc_release(v10);
    if ( a5 )
      goto LABEL_20;
  }
  else
  {
    v11 = 0;
    v12 = 0;
    if ( a5 )
    {
LABEL_20:
      v15 = objc_retainAutorelease(v12);
      *a5 = v12;
    }
  }
  if ( a6 )
  {
    v16 = objc_retainAutorelease(v11);
    *a6 = v11;
  }
  objc_release(v11);
  objc_release(v12);
  objc_release(v9);
}
