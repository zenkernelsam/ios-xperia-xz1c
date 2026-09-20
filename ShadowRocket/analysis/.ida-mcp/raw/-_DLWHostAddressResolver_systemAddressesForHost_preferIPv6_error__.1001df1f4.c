// -[DLWHostAddressResolver systemAddressesForHost:preferIPv6:error:] @ 0x1001df1f4
id __cdecl -[DLWHostAddressResolver systemAddressesForHost:preferIPv6:error:](
        DLWHostAddressResolver *self,
        SEL a2,
        id a3,
        bool a4,
        id *a5)
{
  _BOOL4 v6; // w23
  id v9; // x0
  int v10; // w0
  int v11; // w22
  NSString *v12; // x21
  id v13; // x0
  NSString *v14; // x20
  void *v15; // x22
  addrinfo *v16; // x25
  int ai_family; // w8
  int v18; // w27
  NSString *v19; // x24
  addrinfo *v20; // x0
  void *v22; // x0
  NSString *v23; // x0
  addrinfo *v24; // [xsp+8h] [xbp-C8h] BYREF
  addrinfo v25; // [xsp+10h] [xbp-C0h] BYREF
  char v26[46]; // [xsp+4Ah] [xbp-86h] BYREF

  v6 = a4;
  *(_QWORD *)&v25.ai_flags = 0;
  memset(&v25.ai_addrlen, 0, 32);
  *(_QWORD *)&v25.ai_socktype = 0x600000001LL;
  v9 = objc_retainAutorelease(a3);
  v10 = getaddrinfo((const char *)objc_msgSend(a3, "UTF8String"), 0, &v25, &v24);
  if ( !v10 )
  {
    v12 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    v15 = objc_retainAutoreleasedReturnValue(+[NSMutableSet set](&OBJC_CLASS___NSMutableSet, "set"));
    v16 = v24;
    if ( !v24 )
    {
      v20 = 0;
      goto LABEL_22;
    }
    while ( 1 )
    {
      ai_family = v16->ai_family;
      if ( ai_family == 30 )
      {
        if ( inet_ntop(30, &v16->ai_addr->sa_data[6], v26, 0x2Eu) )
        {
          v18 = 1;
LABEL_11:
          v19 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v26));
          goto LABEL_13;
        }
      }
      else if ( ai_family == 2 )
      {
        v18 = 0;
        if ( !inet_ntop(2, &v16->ai_addr->sa_data[2], v26, 0x2Eu) )
        {
          v19 = 0;
          goto LABEL_13;
        }
        goto LABEL_11;
      }
      v19 = 0;
      v18 = 0;
LABEL_13:
      if ( -[NSString length](v19, "length") && ((unsigned int)objc_msgSend(v15, "containsObject:", v19) & 1) == 0 )
      {
        objc_msgSend(v15, "addObject:", v19);
        if ( (v18 & v6) == 1 )
          -[NSString insertObject:atIndex:](v12, "insertObject:atIndex:", v19, 0);
        else
          -[NSString addObject:](v12, "addObject:", v19);
      }
      objc_release(v19);
      v16 = v16->ai_next;
      if ( !v16 )
      {
        v20 = v24;
LABEL_22:
        freeaddrinfo(v20);
        v22 = -[NSString count](v12, "count");
        if ( a5 && !v22 )
          *a5 = objc_autorelease(
                  objc_retainAutoreleasedReturnValue(
                    -[DLWHostAddressResolver errorWithCode:description:](
                      self,
                      "errorWithCode:description:",
                      -2,
                      CFSTR("Host address resolve failed"))));
        if ( -[NSString count](v12, "count") )
          v23 = v12;
        else
          v23 = 0;
        v14 = objc_retain(v23);
        objc_release(v15);
LABEL_29:
        objc_release(v12);
        return objc_autoreleaseReturnValue(v14);
      }
    }
  }
  if ( a5 )
  {
    v11 = v10;
    v12 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("getaddrinfo failed: %s"),
              gai_strerror(v10)));
    v13 = objc_autorelease(objc_retainAutoreleasedReturnValue(-[DLWHostAddressResolver errorWithCode:description:](self, "errorWithCode:description:", v11, v12)));
    v14 = 0;
    *a5 = v13;
    goto LABEL_29;
  }
  return objc_autoreleaseReturnValue(0);
}
