// -[DLWTcpRelaySocket connectToHost:port:] @ 0x1000b5498
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWTcpRelaySocket connectToHost:port:](DLWTcpRelaySocket *self, SEL a2, id a3, unsigned __int16 a4)
{
  void *v4; // x22
  id v6; // x20
  DLWServer *v7; // x23
  id v8; // x19
  DLWServer *v9; // x23
  DLWServer *v10; // x22
  id v11; // x23
  DLWServer *v12; // x20
  DLWRuleManager *v13; // x24
  id v14; // x23
  DLWLogger *v15; // x24
  NSString *v16; // x25
  id v17; // x24
  DLWTcpRelaySocket *v18; // x21
  DLWDNSTunnel *v19; // x24
  OS_dispatch_queue *v20; // x25
  DLWTcpRelaySocket *v21; // x21
  _QWORD v22[4]; // [xsp+18h] [xbp-78h] BYREF
  id v23; // [xsp+38h] [xbp-58h]
  id v24; // [xsp+40h] [xbp-50h]
  __int16 v25; // [xsp+48h] [xbp-48h]

  v4 = (void *)a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServer last](v7, "last"));
  objc_release(v7);
  if ( (unsigned int)objc_msgSend(v8, "shouldCloseOnChainMissing") )
  {
    -[DLWRelaySocket notifyDelegateDidClose](self, "notifyDelegateDidClose");
    -[DLWTcpRelaySocket close](self, "close");
  }
  else
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket last](self, "last"));
    objc_release(v9);
    if ( v9 )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket last](self, "last"));
      v11 = objc_retainAutoreleasedReturnValue(-[DLWServer finalHost](v10, "finalHost"));
      objc_release(v6);
      objc_release(v10);
      v12 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket last](self, "last"));
      v4 = (void *)-[DLWServer finalPort](v12, "finalPort");
      objc_release(v12);
      v6 = v11;
    }
    v13 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v14 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager resolvePtrWithDomain:](v13, "resolvePtrWithDomain:", v6));
    objc_release(v13);
    if ( v14 )
    {
      if ( byte_100804E10 == 1 )
      {
        v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v16 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket socketId](self, "socketId"));
        -[DLWLogger log:format:](
          v15,
          "log:format:",
          3,
          CFSTR("relay socket <%@> config resolve host => %@ ptr => %@"),
          v16,
          v6,
          v14);
        objc_release(v16);
        objc_release(v15);
      }
      v17 = objc_retain(v14);
      objc_release(v6);
      v6 = v17;
    }
    if ( (unsigned int)objc_msgSend(v8, "supportsIPOnly") && !(unsigned int)objc_msgSend(v6, "maybeIpAddress") )
    {
      v18 = objc_retain(self);
      v19 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
      v20 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](v18, "queue"));
      v22[0] = _NSConcreteStackBlock;
      v22[1] = 3254779904LL;
      v22[2] = sub_1000B576C;
      v22[3] = &unk_10071A9A0;
      v23 = v18;
      v25 = (__int16)v4;
      v24 = objc_retain(v8);
      v21 = objc_retain(v18);
      -[DLWDNSTunnel lookup:queue:block:](v19, "lookup:queue:block:", v6, v20, v22);
      objc_release(v20);
      objc_release(v19);
      objc_release(v24);
      objc_release(v23);
      objc_release(v21);
    }
    else
    {
      -[DLWTcpRelaySocket connectToHost:port:server:](self, "connectToHost:port:server:", v6, v4, v8);
    }
    objc_release(v14);
  }
  objc_release(v8);
  objc_release(v6);
}
