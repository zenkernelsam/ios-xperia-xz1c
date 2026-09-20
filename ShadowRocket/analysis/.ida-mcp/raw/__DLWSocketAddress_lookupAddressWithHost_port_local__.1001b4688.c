// +[DLWSocketAddress lookupAddressWithHost:port:local:] @ 0x1001b4688 size=0x364
// local variable allocation has failed, the output may be wrong!
id __cdecl +[DLWSocketAddress lookupAddressWithHost:port:local:](id a1, SEL a2, id a3, unsigned __int16 a4, bool a5)
{
  _BOOL4 v5; // w20
  __int64 v6; // x21
  id v7; // x19
  DLWRuleManager *v8; // x22
  id v9; // x20
  id v10; // x22
  NSData *v11; // x20
  NSData *v12; // x21
  NSMutableArray *v13; // x22
  addrinfo *v15; // x8
  __int64 v16; // x2
  int ai_family; // w9
  addrinfo *v19; // x23
  __int16 v20; // w24
  int v21; // w8
  NSData *v22; // x21
  sockaddr *ai_addr; // x27
  DLWInterfaceManager *v24; // x21
  addrinfo *v25; // x0
  addrinfo v26; // [xsp+10h] [xbp-A0h] BYREF
  addrinfo *v27[2]; // [xsp+48h] [xbp-68h] BYREF

  v5 = a5;
  v6 = a4;
  v7 = objc_retain(a3);
  if ( v5 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager resolvePtrWithDomain:](v8, "resolvePtrWithDomain:", v7));
    objc_release(v8);
    if ( v9 )
    {
      v10 = objc_retain(v9);
      objc_release(v7);
      v7 = v10;
    }
    objc_release(v9);
  }
  if ( ((unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("localhost")) & 1) != 0
    || (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("loopback")) )
  {
    LOWORD(v27[0]) = 528;
    WORD1(v27[0]) = __rev16(v6);
    HIDWORD(v27[0]) = 16777343;
    v27[1] = 0;
    LOWORD(v26.ai_flags) = 7708;
    HIWORD(v26.ai_flags) = WORD1(v27[0]);
    v26.ai_family = 0;
    *(in6_addr *)&v26.ai_socktype = in6addr_loopback;
    LODWORD(v26.ai_canonname) = 0;
    v11 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v27, 16));
    v12 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v26, 28));
    v13 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", 2));
    -[NSMutableArray addObject:](v13, "addObject:", v11);
    -[NSMutableArray addObject:](v13, "addObject:", v12);
    objc_release(v12);
    goto LABEL_8;
  }
  *(_QWORD *)&v26.ai_flags = 0;
  memset(&v26.ai_addrlen, 0, 32);
  *(_QWORD *)&v26.ai_socktype = 0x600000001LL;
  v11 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%hu"), v6));
  if ( getaddrinfo(
         (const char *)objc_msgSend(objc_retainAutorelease(v7), "UTF8String"),
         (const char *)-[NSData UTF8String](objc_retainAutorelease(v11), "UTF8String"),
         &v26,
         v27) )
  {
    v13 = 0;
    goto LABEL_8;
  }
  v15 = v27[0];
  if ( v27[0] )
  {
    v16 = 0;
    do
    {
      ai_family = v15->ai_family;
      if ( ai_family == 30 || ai_family == 2 )
        ++v16;
      v15 = v15->ai_next;
    }
    while ( v15 );
  }
  else
  {
    v16 = 0;
  }
  v13 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", v16));
  v19 = v27[0];
  if ( v27[0] )
  {
    v20 = __rev16(v6);
    while ( 1 )
    {
      v21 = v19->ai_family;
      if ( v21 == 30 )
        break;
      if ( v21 == 2 )
      {
        v22 = objc_retainAutoreleasedReturnValue(
                +[NSData dataWithBytes:length:](
                  &OBJC_CLASS___NSData,
                  "dataWithBytes:length:",
                  v19->ai_addr,
                  v19->ai_addrlen));
        -[NSMutableArray insertObject:atIndex:](v13, "insertObject:atIndex:", v22, 0);
LABEL_29:
        objc_release(v22);
      }
      v19 = v19->ai_next;
      if ( !v19 )
      {
        v25 = v27[0];
        goto LABEL_33;
      }
    }
    ai_addr = v19->ai_addr;
    if ( !*(_WORD *)ai_addr->sa_data )
      *(_WORD *)ai_addr->sa_data = v20;
    v24 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
    *(_DWORD *)&ai_addr[1].sa_data[6] = -[DLWInterfaceManager interfaceIndex](v24, "interfaceIndex");
    objc_release(v24);
    v22 = objc_retainAutoreleasedReturnValue(
            +[NSData dataWithBytes:length:](
              &OBJC_CLASS___NSData,
              "dataWithBytes:length:",
              v19->ai_addr,
              v19->ai_addrlen));
    -[NSMutableArray addObject:](v13, "addObject:", v22);
    goto LABEL_29;
  }
  v25 = 0;
LABEL_33:
  freeaddrinfo(v25);
LABEL_8:
  objc_release(v11);
  objc_release(v7);
  return objc_autoreleaseReturnValue(v13);
}