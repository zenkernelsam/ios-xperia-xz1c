// -[DLWTestTunnel testPendingServersWithMethod:] @ 0x1000d6f00 size=0x530
void __cdecl -[DLWTestTunnel testPendingServersWithMethod:](DLWTestTunnel *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableDictionary *v5; // x21
  void *v6; // x22
  DLWLogger *v7; // x21
  NSMutableDictionary *v8; // x20
  NSMutableDictionary *v9; // x21
  unsigned __int64 v10; // x23
  NSMutableArray *v11; // x21
  char *v12; // x22
  char *v13; // x21
  DLWLogger *v14; // x22
  char *i; // x22
  NSMutableArray *v16; // x26
  void *v17; // x25
  DLWIcmpPing *v18; // x26
  OS_dispatch_queue *v19; // x27
  DLWIcmpPing *v20; // x26
  NSMutableDictionary *v21; // x27
  void *v22; // x28
  void *v23; // x27
  void *v24; // x27
  DLWTcpPing *v25; // x26
  OS_dispatch_queue *v26; // x27
  NSMutableDictionary *v27; // x27
  void *v28; // x28
  void *v29; // x27
  DLWTestStream *v30; // x26
  OS_dispatch_queue *v31; // x27
  NSURL *v32; // x28
  NSMutableDictionary *v33; // x27
  void *v34; // x28
  NSMutableArray *v35; // x22

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel pingStreams](self, "pingStreams"));
  v6 = -[NSMutableDictionary count](v5, "count");
  objc_release(v5);
  if ( (unsigned __int64)v6 >= 5 )
  {
    if ( byte_100804E10 == 1 )
    {
      v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel pingStreams](self, "pingStreams"));
      -[DLWLogger log:format:](
        v7,
        "log:format:",
        3,
        CFSTR("test server current active streams => %ld"),
        -[NSMutableDictionary count](v8, "count"));
LABEL_20:
      objc_release(v8);
      objc_release(v7);
      goto LABEL_21;
    }
    goto LABEL_21;
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel pingStreams](self, "pingStreams"));
  v10 = 5LL - (_QWORD)-[NSMutableDictionary count](v9, "count");
  objc_release(v9);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel pendingServers](self, "pendingServers"));
  v12 = (char *)-[NSMutableArray count](v11, "count");
  objc_release(v11);
  if ( (unsigned __int64)v12 >= v10 )
    v13 = (char *)v10;
  else
    v13 = v12;
  if ( byte_100804E10 == 1 )
  {
    v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v14, "log:format:", 3, CFSTR("test server executing ping streams => %ld"), v13);
    objc_release(v14);
  }
  if ( v13 )
  {
    for ( i = 0; v13 != i; ++i )
    {
      v16 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel pendingServers](self, "pendingServers"));
      v17 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndexedSubscript:](v16, "objectAtIndexedSubscript:", i));
      objc_release(v16);
      if ( (unsigned int)objc_msgSend(v4, "isEqualToString:", CFSTR("ICMP")) )
      {
        v18 = objc_alloc(&OBJC_CLASS___DLWIcmpPing);
        v19 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel queue](self, "queue"));
        v20 = -[DLWIcmpPing initWithDelegate:dispatchQueue:](v18, "initWithDelegate:dispatchQueue:", self, v19);
        objc_release(v19);
        -[DLWIcmpPing setSentinel:](v20, "setSentinel:", -[DLWTestTunnel sentinel](self, "sentinel"));
        v21 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel pingStreams](self, "pingStreams"));
        v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "uuid"));
        -[NSMutableDictionary setObject:forKeyedSubscript:](v21, "setObject:forKeyedSubscript:", v20, v22);
        objc_release(v22);
        objc_release(v21);
        v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "uuid"));
        -[DLWIcmpPing setUserData:](v20, "setUserData:", v23);
        objc_release(v23);
        v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "host"));
        -[DLWIcmpPing connectToHost:](v20, "connectToHost:", v24);
      }
      else
      {
        if ( !(unsigned int)objc_msgSend(v4, "isEqualToString:", CFSTR("TCP")) )
        {
          v30 = objc_alloc(&OBJC_CLASS___DLWTestStream);
          v31 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel queue](self, "queue"));
          v32 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel URL](self, "URL"));
          v20 = -[DLWTestStream initWithDelegate:queue:server:URL:](
                  v30,
                  "initWithDelegate:queue:server:URL:",
                  self,
                  v31,
                  v17,
                  v32);
          objc_release(v32);
          objc_release(v31);
          -[DLWIcmpPing setSentinel:](v20, "setSentinel:", -[DLWTestTunnel sentinel](self, "sentinel"));
          v33 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel pingStreams](self, "pingStreams"));
          v34 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "uuid"));
          -[NSMutableDictionary setObject:forKeyedSubscript:](v33, "setObject:forKeyedSubscript:", v20, v34);
          objc_release(v34);
          objc_release(v33);
          -[DLWIcmpPing start](v20, "start");
          goto LABEL_17;
        }
        v25 = objc_alloc(&OBJC_CLASS___DLWTcpPing);
        v26 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel queue](self, "queue"));
        v20 = -[DLWTcpPing initWithDelegate:dispatchQueue:](v25, "initWithDelegate:dispatchQueue:", self, v26);
        objc_release(v26);
        -[DLWIcmpPing setSentinel:](v20, "setSentinel:", -[DLWTestTunnel sentinel](self, "sentinel"));
        v27 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel pingStreams](self, "pingStreams"));
        v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "uuid"));
        -[NSMutableDictionary setObject:forKeyedSubscript:](v27, "setObject:forKeyedSubscript:", v20, v28);
        objc_release(v28);
        objc_release(v27);
        v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "uuid"));
        -[DLWIcmpPing setUserData:](v20, "setUserData:", v29);
        objc_release(v29);
        v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "host"));
        -[DLWIcmpPing connectToHost:port:](v20, "connectToHost:port:", v24, objc_msgSend(v17, "finalPort"));
      }
      objc_release(v24);
LABEL_17:
      objc_release(v20);
      objc_release(v17);
    }
  }
  v35 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel pendingServers](self, "pendingServers"));
  -[NSMutableArray removeObjectsInRange:](v35, "removeObjectsInRange:", 0, v13);
  objc_release(v35);
  if ( (byte_100804E10 & 1) != 0 )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel pendingServers](self, "pendingServers"));
    -[DLWLogger log:format:](
      v7,
      "log:format:",
      3,
      CFSTR("test server pending ping servers => %ld"),
      -[NSMutableDictionary count](v8, "count"));
    goto LABEL_20;
  }
LABEL_21:
  objc_release(v4);
}