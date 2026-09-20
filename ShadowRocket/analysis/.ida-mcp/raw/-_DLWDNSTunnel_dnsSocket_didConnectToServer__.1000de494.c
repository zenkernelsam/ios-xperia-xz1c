// -[DLWDNSTunnel dnsSocket:didConnectToServer:] @ 0x1000de494 size=0x24c
void __cdecl -[DLWDNSTunnel dnsSocket:didConnectToServer:](DLWDNSTunnel *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  DLWRuleManager *v6; // x21
  unsigned int v7; // w22
  DLWRuleManager *v8; // x22
  NSString *v9; // x21
  DLWDNSQuery *v10; // x22
  DLWLogger *v11; // x23
  NSString *v12; // x24
  void *v13; // x25
  id v14; // x23
  OS_dispatch_queue *v15; // x24
  void *v16; // x24
  id v17; // x24
  OS_dispatch_queue *v18; // x20
  _QWORD v19[4]; // [xsp+18h] [xbp-68h] BYREF
  id v20; // [xsp+38h] [xbp-48h]

  v5 = objc_retain(a3);
  v6 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v7 = -[DLWRuleManager allowDNSProbe](v6, "allowDNSProbe");
  objc_release(v6);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager IPv6PoberServer](v8, "IPv6PoberServer"));
    objc_release(v8);
    v10 = -[DLWDNSQuery initWithDelegate:host:](
            objc_alloc(&OBJC_CLASS___DLWDNSQuery),
            "initWithDelegate:host:",
            self,
            v9);
    if ( byte_100804E10 == 1 )
    {
      v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery host](v10, "host"));
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "server"));
      -[DLWLogger log:format:](v11, "log:format:", 3, CFSTR("dns probe send ipv4 %@ to %@"), v12, v13);
      objc_release(v13);
      objc_release(v12);
      objc_release(v11);
    }
    v19[0] = _NSConcreteStackBlock;
    v19[1] = 3254779904LL;
    v19[2] = sub_1000DE6E0;
    v19[3] = &unk_10071B468;
    v14 = objc_retain(v5);
    v20 = v14;
    v15 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queue](self, "queue"));
    -[DLWDNSQuery transferBlock:queue:](v10, "transferBlock:queue:", v19, v15);
    objc_release(v15);
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "socketId"));
    -[DLWDNSQuery addSocketId:](v10, "addSocketId:", v16);
    objc_release(v16);
    v17 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery aData](v10, "aData"));
    objc_msgSend(v14, "writeDNSData:type:", v17, 1);
    objc_release(v17);
    -[DLWDNSQuery clear](v10, "clear");
    v18 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queue](self, "queue"));
    -[DLWDNSQuery startWithQueue:](v10, "startWithQueue:", v18);
    objc_release(v18);
    objc_release(v20);
    objc_release(v10);
    objc_release(v9);
  }
  objc_release(v5);
}