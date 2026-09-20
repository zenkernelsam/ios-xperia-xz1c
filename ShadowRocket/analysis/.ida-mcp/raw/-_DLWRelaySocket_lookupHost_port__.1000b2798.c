// -[DLWRelaySocket lookupHost:port:] @ 0x1000b2798
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWRelaySocket lookupHost:port:](DLWRelaySocket *self, SEL a2, id a3, unsigned __int16 a4)
{
  __int64 v4; // x23
  id v6; // x19
  DLWLogger *v7; // x20
  NSString *v8; // x21
  DLWRuleManager *v9; // x21
  id v10; // x20
  DLWLogger *v11; // x21
  NSString *v12; // x24
  id v13; // x21
  DLWSocketAddress *v14; // x21
  DLWServer *v15; // x23
  unsigned int v16; // w24
  DLWServer *v17; // x23
  OS_dispatch_queue *v18; // x22
  DLWServer *v19; // x24
  unsigned __int8 v20; // w25
  id v21; // x24
  __int64 v22; // x25
  DLWServer *v23; // x24
  unsigned int v24; // w25
  DLWServer *v25; // x25
  DLWDNSTunnel *v26; // x26
  OS_dispatch_queue *v27; // x22
  _QWORD v28[4]; // [xsp+20h] [xbp-C0h] BYREF
  id v29; // [xsp+40h] [xbp-A0h]
  id v30; // [xsp+48h] [xbp-98h] BYREF
  __int16 v31; // [xsp+50h] [xbp-90h]
  _QWORD v32[4]; // [xsp+58h] [xbp-88h] BYREF
  id v33; // [xsp+78h] [xbp-68h]
  id v34; // [xsp+80h] [xbp-60h] BYREF
  id location; // [xsp+88h] [xbp-58h] BYREF

  v4 = a4;
  v6 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket socketId](self, "socketId"));
    -[DLWLogger log:format:](v7, "log:format:", 3, CFSTR("relay socket <%@> => lookup host => %@:%hu"), v8, v6, v4);
    objc_release(v8);
    objc_release(v7);
  }
  -[DLWRelaySocket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  v9 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager resolvePtrWithDomain:](v9, "resolvePtrWithDomain:", v6));
  objc_release(v9);
  if ( v10 )
  {
    if ( byte_100804E10 == 1 )
    {
      v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket socketId](self, "socketId"));
      -[DLWLogger log:format:](
        v11,
        "log:format:",
        3,
        CFSTR("relay socket <%@> config resolve host => %@ ptr => %@"),
        v12,
        v6,
        v10);
      objc_release(v12);
      objc_release(v11);
    }
    v13 = objc_retain(v10);
    objc_release(v6);
    v6 = v13;
  }
  v14 = objc_retainAutoreleasedReturnValue(+[DLWSocketAddress addressWithHost:port:](&OBJC_CLASS___DLWSocketAddress, "addressWithHost:port:", v6, v4));
  if ( v14 )
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
    v16 = -[DLWServer supportsRemoteECH](v15, "supportsRemoteECH");
    objc_release(v15);
    if ( v16 )
    {
      objc_initWeak(&location, self);
      v17 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
      v18 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
      v32[0] = _NSConcreteStackBlock;
      v32[1] = 3254779904LL;
      v32[2] = sub_1000B2BF4;
      v32[3] = &unk_100718F80;
      objc_copyWeak(&v34, &location);
      v33 = objc_retain(v14);
      -[DLWServer prepareRemoteECHWithQueue:block:](v17, "prepareRemoteECHWithQueue:block:", v18, v32);
      objc_release(v18);
      objc_release(v17);
      objc_release(v33);
      objc_destroyWeak(&v34);
      objc_destroyWeak(&location);
    }
    else
    {
      -[DLWRelaySocket connectToAddress:](self, "connectToAddress:", v14);
    }
  }
  else
  {
    if ( -[DLWRelaySocket dnsRelay](self, "dnsRelay") )
    {
      v19 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
      v20 = -[DLWServer supportsECH](v19, "supportsECH");
      objc_release(v19);
      if ( (v20 & 1) != 0 )
      {
        v21 = 0;
        v22 = 90;
      }
      else
      {
        v23 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
        v24 = -[DLWServer supportsRemoteECH](v23, "supportsRemoteECH");
        objc_release(v23);
        if ( v24 )
        {
          v25 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
          v21 = objc_retainAutoreleasedReturnValue(-[DLWServer serverECH](v25, "serverECH"));
          objc_release(v25);
        }
        else
        {
          v21 = 0;
        }
        v22 = 26;
      }
    }
    else
    {
      v21 = 0;
      v22 = 10;
    }
    objc_initWeak(&location, self);
    v26 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
    v27 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
    v28[0] = _NSConcreteStackBlock;
    v28[1] = 3254779904LL;
    v28[2] = sub_1000B2C3C;
    v28[3] = &unk_100719C48;
    objc_copyWeak(&v30, &location);
    v29 = objc_retain(v6);
    v31 = v4;
    -[DLWDNSTunnel lookup:options:ech:queue:block:](v26, "lookup:options:ech:queue:block:", v29, v22, v21, v27, v28);
    objc_release(v27);
    objc_release(v26);
    objc_release(v29);
    objc_destroyWeak(&v30);
    objc_destroyWeak(&location);
    objc_release(v21);
  }
  objc_release(v14);
  objc_release(v10);
  objc_release(v6);
}
