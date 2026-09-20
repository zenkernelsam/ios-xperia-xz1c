// -[DLWL3UdpRelaySocket connectToHost:port:] @ 0x1000b3700 size=0x2d0
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWL3UdpRelaySocket connectToHost:port:](DLWL3UdpRelaySocket *self, SEL a2, id a3, unsigned __int16 a4)
{
  __int64 v4; // x21
  id v6; // x19
  DLWLogger *v7; // x20
  NSString *v8; // x23
  DLWRuleManager *v9; // x23
  id v10; // x20
  DLWLogger *v11; // x23
  NSString *v12; // x24
  id v13; // x23
  DLWSocketAddress *v14; // x23
  DLWServer *v15; // x21
  id v16; // x24
  DLWServer *v17; // x24
  DLWLowSocket *v18; // x25
  OS_dispatch_queue *v19; // x22
  _QWORD v20[4]; // [xsp+18h] [xbp-78h] BYREF
  id v21; // [xsp+38h] [xbp-58h] BYREF
  __int16 v22; // [xsp+40h] [xbp-50h]
  id location; // [xsp+48h] [xbp-48h] BYREF

  v4 = a4;
  v6 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket socketId](self, "socketId"));
    -[DLWLogger log:format:](v7, "log:format:", 3, CFSTR("relay socket <%@> => connect host => %@:%hu"), v8, v6, v4);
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
    v16 = objc_retainAutoreleasedReturnValue(-[DLWServer sessionWithDelegate:address:](v15, "sessionWithDelegate:address:", self, v14));
    -[DLWL3UdpRelaySocket setSession:](self, "setSession:", v16);
    objc_release(v16);
    objc_release(v15);
    -[DLWRelaySocket notifyDelegateDidConnectToAddress:async:](self, "notifyDelegateDidConnectToAddress:async:", v14, 0);
  }
  else
  {
    objc_initWeak(&location, self);
    v17 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
    v18 = objc_retainAutoreleasedReturnValue(-[DLWServer lowSocket](v17, "lowSocket"));
    v19 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
    v20[0] = _NSConcreteStackBlock;
    v20[1] = 3254779904LL;
    v20[2] = sub_1000B39F4;
    v20[3] = &unk_10071A970;
    objc_copyWeak(&v21, &location);
    v22 = v4;
    -[DLWLowSocket lookup:queue:block:](v18, "lookup:queue:block:", v6, v19, v20);
    objc_release(v19);
    objc_release(v18);
    objc_release(v17);
    objc_destroyWeak(&v21);
    objc_destroyWeak(&location);
  }
  objc_release(v14);
  objc_release(v10);
  objc_release(v6);
}