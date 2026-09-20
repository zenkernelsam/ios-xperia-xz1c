// +[GCDAsyncSocket lookupHost:port:error:] @ 0x1002214a8 size=0x310
// local variable allocation has failed, the output may be wrong!
id __cdecl +[GCDAsyncSocket lookupHost:port:error:](id a1, SEL a2, id a3, unsigned __int16 a4, id *a5)
{
  __int64 v6; // x24
  id v8; // x20
  NSData *v9; // x21
  NSData *v10; // x22
  NSMutableArray *v11; // x23
  void *v12; // x21
  id v13; // x0
  NSString *v15; // x22
  __int64 v16; // x0
  __int64 v17; // x2
  addrinfo *v18; // x8
  __int64 v19; // x2
  int ai_family; // w9
  addrinfo *v22; // x25
  __int16 v23; // w26
  int v24; // w8
  sockaddr *ai_addr; // x2
  NSData *v26; // x24
  addrinfo *v27; // x0
  addrinfo v28; // [xsp+10h] [xbp-A0h] BYREF
  addrinfo *v29[2]; // [xsp+48h] [xbp-68h] BYREF

  v6 = a4;
  v8 = objc_retain(a3);
  if ( ((unsigned int)objc_msgSend(v8, "isEqualToString:", CFSTR("localhost")) & 1) == 0
    && !(unsigned int)objc_msgSend(v8, "isEqualToString:", CFSTR("loopback")) )
  {
    v15 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%hu"), v6));
    *(_QWORD *)&v28.ai_flags = 0;
    memset(&v28.ai_addrlen, 0, 32);
    *(_QWORD *)&v28.ai_socktype = 0x600000001LL;
    v16 = getaddrinfo(
            (const char *)objc_msgSend(objc_retainAutorelease(v8), "UTF8String"),
            -[NSString UTF8String](objc_retainAutorelease(v15), "UTF8String"),
            &v28,
            v29);
    if ( (_DWORD)v16 )
    {
      v17 = v16;
      v11 = 0;
      goto LABEL_8;
    }
    v18 = v29[0];
    if ( v29[0] )
    {
      v19 = 0;
      do
      {
        ai_family = v18->ai_family;
        if ( ai_family == 30 || ai_family == 2 )
          ++v19;
        v18 = v18->ai_next;
      }
      while ( v18 );
    }
    else
    {
      v19 = 0;
    }
    v11 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", v19));
    v22 = v29[0];
    if ( !v29[0] )
    {
      v27 = 0;
LABEL_30:
      freeaddrinfo(v27);
      if ( -[NSMutableArray count](v11, "count") )
      {
        v12 = 0;
LABEL_32:
        objc_release(v15);
        if ( !a5 )
          goto LABEL_5;
        goto LABEL_4;
      }
      v17 = 4;
LABEL_8:
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "gaiError:", v17));
      goto LABEL_32;
    }
    v23 = __rev16(v6);
    while ( 1 )
    {
      v24 = v22->ai_family;
      if ( v24 == 30 )
        break;
      if ( v24 == 2 )
      {
        ai_addr = v22->ai_addr;
LABEL_26:
        v26 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", ai_addr, v22->ai_addrlen));
        -[NSMutableArray addObject:](v11, "addObject:", v26);
        objc_release(v26);
      }
      v22 = v22->ai_next;
      if ( !v22 )
      {
        v27 = v29[0];
        goto LABEL_30;
      }
    }
    ai_addr = v22->ai_addr;
    if ( !*(_WORD *)ai_addr->sa_data )
      *(_WORD *)ai_addr->sa_data = v23;
    goto LABEL_26;
  }
  LOWORD(v29[0]) = 528;
  WORD1(v29[0]) = __rev16(v6);
  HIDWORD(v29[0]) = 16777343;
  v29[1] = 0;
  LOWORD(v28.ai_flags) = 7708;
  HIWORD(v28.ai_flags) = WORD1(v29[0]);
  v28.ai_family = 0;
  *(in6_addr *)&v28.ai_socktype = in6addr_loopback;
  LODWORD(v28.ai_canonname) = 0;
  v9 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v29, 16));
  v10 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v28, 28));
  v11 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", 2));
  -[NSMutableArray addObject:](v11, "addObject:", v9);
  -[NSMutableArray addObject:](v11, "addObject:", v10);
  objc_release(v10);
  objc_release(v9);
  v12 = 0;
  if ( a5 )
  {
LABEL_4:
    v13 = objc_retainAutorelease(v12);
    *a5 = v12;
  }
LABEL_5:
  objc_release(v12);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v11);
}