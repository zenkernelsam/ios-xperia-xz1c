// -[DLWLowSocket setupNetworkWithAddresses:nameservers:mtu:] @ 0x10002443c size=0x6b0
void __cdecl -[DLWLowSocket setupNetworkWithAddresses:nameservers:mtu:](
        DLWLowSocket *self,
        SEL a2,
        id a3,
        id a4,
        int a5)
{
  id v7; // x19
  void *v8; // x0
  void *v9; // x23
  __int64 v10; // x26
  void *i; // x27
  id v12; // x21
  void *v13; // x0
  void *v14; // x28
  NSCharacterSet *v15; // x22
  void *v16; // x28
  DLWLogger *v17; // x21
  NSString *v18; // x22
  unsigned int v19; // w8
  DLWLogger *v20; // x21
  NSString *v21; // x22
  DLWLogger *v22; // x21
  NSString *v23; // x22
  id v24; // x22
  void *v25; // x0
  void *v26; // x23
  __int64 v27; // x27
  void *j; // x24
  void *v29; // x21
  NSCharacterSet *v30; // x26
  void *v31; // x25
  DLWLogger *v32; // x21
  NSString *v33; // x26
  __int64 v34; // x3
  NSData *v35; // x21
  NSMutableSet *v36; // x26
  NSMutableSet *v37; // x21
  void *v38; // x23
  DLWLogger *v39; // x21
  NSString *v40; // x23
  NSData *v41; // x21
  NSMutableSet *v42; // x23
  DLWLwipContext *lwipContext; // x21
  id v44; // x23
  id v45; // x24
  id v46; // [xsp+10h] [xbp-220h]
  unsigned __int16 v47; // [xsp+1Ch] [xbp-214h]
  int v48; // [xsp+2Ch] [xbp-204h] BYREF
  __int128 v49; // [xsp+30h] [xbp-200h] BYREF
  __int128 v50; // [xsp+40h] [xbp-1F0h]
  __int128 v51; // [xsp+50h] [xbp-1E0h]
  __int128 v52; // [xsp+60h] [xbp-1D0h]
  __int128 v53; // [xsp+70h] [xbp-1C0h] BYREF
  __int128 v54; // [xsp+80h] [xbp-1B0h]
  __int128 v55; // [xsp+90h] [xbp-1A0h]
  __int128 v56; // [xsp+A0h] [xbp-190h]
  ip6_addr_packed v57; // [xsp+B0h] [xbp-180h] BYREF
  __int64 v58; // [xsp+C0h] [xbp-170h]
  _BYTE v59[128]; // [xsp+C8h] [xbp-168h] BYREF
  _BYTE v60[128]; // [xsp+148h] [xbp-E8h] BYREF

  v47 = a5;
  v7 = objc_retain(a3);
  v46 = objc_retain(a4);
  v57 = (ip6_addr_packed)0LL;
  v58 = 0;
  v53 = 0u;
  v54 = 0u;
  v55 = 0u;
  v56 = 0u;
  v8 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v53, v60, 16);
  if ( v8 )
  {
    v9 = v8;
    v10 = *(_QWORD *)v54;
    do
    {
      for ( i = 0; i != v9; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v54 != v10 )
          objc_enumerationMutation(v7);
        v12 = objc_retain(*(id *)(*((_QWORD *)&v53 + 1) + 8LL * (_QWORD)i));
        v13 = objc_msgSend(v12, "rangeOfString:", CFSTR("/"));
        if ( v13 != (void *)0x7FFFFFFFFFFFFFFFLL )
        {
          v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "substringToIndex:", v13));
          objc_release(v12);
          v12 = v14;
        }
        v15 = objc_retainAutoreleasedReturnValue(
                +[NSCharacterSet whitespaceAndNewlineCharacterSet](
                  &OBJC_CLASS___NSCharacterSet,
                  "whitespaceAndNewlineCharacterSet"));
        v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "stringByTrimmingCharactersInSet:", v15));
        objc_release(v12);
        objc_release(v15);
        if ( objc_msgSend(v16, "length") )
        {
          if ( (unsigned int)ipaddr_aton(objc_msgSend(objc_retainAutorelease(v16), "UTF8String"), &v57) )
          {
            if ( BYTE4(v58) == 6 )
            {
              if ( byte_100804E10 == 1 )
              {
                v22 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                v23 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
                -[DLWLogger log:format:](v22, "log:format:", 3, CFSTR("lwip <%@> ip6 address => %@"), v23, v16);
                objc_release(v23);
                objc_release(v22);
              }
              self->server_ip6 = v57;
              -[DLWLowSocket setPreferIPv6:](
                self,
                "setPreferIPv6:",
                (unsigned int)-[DLWLowSocket supportsIPv4](self, "supportsIPv4") ^ 1);
              -[DLWLowSocket setSupportsIPv6:](self, "setSupportsIPv6:", 1);
            }
            else if ( !BYTE4(v58) )
            {
              if ( byte_100804E10 == 1
                && (v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance")),
                    v18 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid")),
                    -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("lwip <%@> ip4 address => %@"), v18, v16),
                    objc_release(v18),
                    objc_release(v17),
                    BYTE4(v58)) )
              {
                v19 = 0;
              }
              else
              {
                v19 = v57.addr[0];
              }
              self->server_ip.addr = v19;
              -[DLWLowSocket setSupportsIPv4:](self, "setSupportsIPv4:", 1);
            }
          }
          else
          {
            v57 = (ip6_addr_packed)0LL;
            v58 = 0;
            if ( byte_100804E10 == 1 )
            {
              v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              v21 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
              -[DLWLogger log:format:](v20, "log:format:", 3, CFSTR("lwip <%@> invalid address => %@"), v21, v16);
              objc_release(v21);
              objc_release(v20);
            }
          }
        }
        objc_release(v16);
      }
      v9 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v53, v60, 16);
    }
    while ( v9 );
  }
  v51 = 0u;
  v52 = 0u;
  v49 = 0u;
  v50 = 0u;
  v24 = objc_retain(v46);
  v25 = objc_msgSend(v24, "countByEnumeratingWithState:objects:count:", &v49, v59, 16);
  if ( v25 )
  {
    v26 = v25;
    v27 = *(_QWORD *)v50;
    do
    {
      for ( j = 0; j != v26; j = (char *)j + 1 )
      {
        if ( *(_QWORD *)v50 != v27 )
          objc_enumerationMutation(v24);
        v29 = *(void **)(*((_QWORD *)&v49 + 1) + 8LL * (_QWORD)j);
        v30 = objc_retainAutoreleasedReturnValue(
                +[NSCharacterSet whitespaceAndNewlineCharacterSet](
                  &OBJC_CLASS___NSCharacterSet,
                  "whitespaceAndNewlineCharacterSet"));
        v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v29, "stringByTrimmingCharactersInSet:", v30));
        objc_release(v30);
        if ( objc_msgSend(v31, "length") )
        {
          if ( (unsigned int)ipaddr_aton(objc_msgSend(objc_retainAutorelease(v31), "UTF8String"), &v57) )
          {
            if ( byte_100804E10 == 1 )
            {
              v32 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              v33 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
              -[DLWLogger log:format:](v32, "log:format:", 3, CFSTR("lwip <%@> set dns => [%@]"), v33, v31);
              objc_release(v33);
              objc_release(v32);
            }
            if ( BYTE4(v58) )
              v34 = 20;
            else
              v34 = 4;
            v35 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v57, v34));
            v36 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket nameservers](self, "nameservers"));
            -[NSMutableSet addObject:](v36, "addObject:", v35);
            objc_release(v36);
            objc_release(v35);
          }
          else
          {
            v57 = (ip6_addr_packed)0LL;
            v58 = 0;
          }
        }
        objc_release(v31);
      }
      v26 = objc_msgSend(v24, "countByEnumeratingWithState:objects:count:", &v49, v59, 16);
    }
    while ( v26 );
  }
  objc_release(v24);
  v37 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket nameservers](self, "nameservers"));
  v38 = -[NSMutableSet count](v37, "count");
  objc_release(v37);
  if ( !v38 )
  {
    if ( byte_100804E10 == 1 )
    {
      v39 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v40 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
      -[DLWLogger log:format:](v39, "log:format:", 3, CFSTR("lwip <%@> set dns => 1.1.1.1"), v40);
      objc_release(v40);
      objc_release(v39);
    }
    v48 = 16843009;
    v41 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v48, 4));
    v42 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket nameservers](self, "nameservers"));
    -[NSMutableSet addObject:](v42, "addObject:", v41);
    objc_release(v42);
    objc_release(v41);
  }
  -[DLWLowSocket setMtu:](self, "setMtu:", v47);
  if ( !-[DLWLowSocket mtu](self, "mtu") )
    -[DLWLowSocket setMtu:](self, "setMtu:", 1420);
  lwipContext = self->_lwipContext;
  if ( lwipContext )
  {
    v44 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket lwipContextIPv4Address](self, "lwipContextIPv4Address"));
    v45 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket lwipContextIPv6Address](self, "lwipContextIPv6Address"));
    -[DLWLwipContext configureWithIPv4Address:IPv6Address:mtu:](
      lwipContext,
      "configureWithIPv4Address:IPv6Address:mtu:",
      v44,
      v45,
      -[DLWLowSocket mtu](self, "mtu"));
    objc_release(v45);
    objc_release(v44);
  }
  objc_release(v24);
  objc_release(v7);
}