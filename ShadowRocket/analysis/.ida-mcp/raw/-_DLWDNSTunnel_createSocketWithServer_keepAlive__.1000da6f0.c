// -[DLWDNSTunnel createSocketWithServer:keepAlive:] @ 0x1000da6f0 size=0x5fc
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWDNSTunnel createSocketWithServer:keepAlive:](DLWDNSTunnel *self, SEL a2, id a3, bool a4)
{
  _BOOL8 v4; // x22
  id v6; // x19
  void *v7; // x20
  DLWLogger *v8; // x23
  void *v9; // x24
  DLWLogger *v10; // x22
  NSMutableSet *v11; // x22
  DLWLogger *v12; // x23
  NSMutableSet *v13; // x23
  NSMutableDictionary *v14; // x23
  void *v15; // x24
  void *v16; // x23
  DLWLogger *v17; // x23
  void *v18; // x24
  __objc2_class **v19; // x25
  const __CFString *v20; // x25
  id v21; // x23
  OS_dispatch_queue *v22; // x24
  void *v23; // x23
  NSMutableDictionary *v24; // x24
  DLWSentinel *v25; // x21

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "uuid"));
  if ( byte_100804E10 == 1 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "address"));
    -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("dns tunnel create dns socket address => %@"), v9);
    objc_release(v9);
    objc_release(v8);
  }
  if ( (unsigned int)objc_msgSend(v6, "isSystem") )
  {
    if ( byte_100804E10 == 1 )
    {
      v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v10, "log:format:", 3, CFSTR("dns system server => %@"), v7);
      objc_release(v10);
    }
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel systemServers](self, "systemServers"));
    -[NSMutableSet addObject:](v11, "addObject:", v7);
    objc_release(v11);
    v4 = 1;
  }
  if ( (unsigned int)objc_msgSend(v6, "isAssigned") )
  {
    if ( byte_100804E10 == 1 )
    {
      v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v12, "log:format:", 3, CFSTR("dns assign server => %@"), v7);
      objc_release(v12);
    }
    v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel assignServers](self, "assignServers"));
    -[NSMutableSet addObject:](v13, "addObject:", v7);
    objc_release(v13);
  }
  v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel alterServers](self, "alterServers"));
  v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "address"));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v14, "setObject:forKeyedSubscript:", v7, v15);
  objc_release(v15);
  objc_release(v14);
  v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "address"));
  LODWORD(v15) = (unsigned int)objc_msgSend(v16, "isEqualToString:", CFSTR("mdns"));
  objc_release(v16);
  if ( !(_DWORD)v15 )
  {
    if ( (unsigned int)objc_msgSend(v6, "isDoH3") )
    {
      if ( byte_100804E10 == 1 )
      {
        v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "address"));
        -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("dns over http3 => %@"), v18);
LABEL_17:
        v19 = &classRef_DLWDoqSocket;
        goto LABEL_33;
      }
    }
    else
    {
      if ( (unsigned int)objc_msgSend(v6, "isDoH") )
      {
        if ( byte_100804E10 == 1 )
        {
          v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "address"));
          -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("dns over https => %@"), v18);
          v19 = &classRef_DLWDohSocket;
          goto LABEL_33;
        }
        v19 = &classRef_DLWDohSocket;
        goto LABEL_40;
      }
      if ( (unsigned int)objc_msgSend(v6, "isDNSCrypt") )
      {
        if ( byte_100804E10 != 1 )
        {
          v19 = &classRef_DLWDNSCryptSocket;
          goto LABEL_40;
        }
        v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "address"));
        -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("dns over dnscrypt => %@"), v18);
        v19 = &classRef_DLWDNSCryptSocket;
        goto LABEL_33;
      }
      if ( ((unsigned int)objc_msgSend(v6, "isDoT") & 1) != 0 || (unsigned int)objc_msgSend(v6, "isTCP") )
      {
        if ( byte_100804E10 != 1 )
        {
          v19 = &classRef_DLWDotSocket;
          goto LABEL_40;
        }
        v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        if ( (unsigned int)objc_msgSend(v6, "isTCP") )
          v20 = CFSTR("tcp");
        else
          v20 = CFSTR("tls");
        v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "address"));
        -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("dns over %@ => %@"), v20, v18);
        v19 = &classRef_DLWDotSocket;
        goto LABEL_33;
      }
      if ( !(unsigned int)objc_msgSend(v6, "isDoQ") )
      {
        if ( !byte_100804E10 )
        {
          v19 = &classRef_DLWDNSPlainSocket;
          goto LABEL_40;
        }
        v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "address"));
        -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("dns over udp => %@"), v18);
        v19 = &classRef_DLWDNSPlainSocket;
        goto LABEL_33;
      }
      if ( byte_100804E10 )
      {
        v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "address"));
        -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("dns over quic => %@"), v18);
        goto LABEL_17;
      }
    }
    v19 = &classRef_DLWDoqSocket;
    goto LABEL_40;
  }
  if ( byte_100804E10 == 1 )
  {
    v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "address"));
    -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("dns over mdns => %@"), v18);
    v19 = &classRef_DLWMDNSSocket;
LABEL_33:
    objc_release(v18);
    objc_release(v17);
    goto LABEL_40;
  }
  v19 = &classRef_DLWMDNSSocket;
LABEL_40:
  v21 = objc_alloc(*v19);
  v22 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queue](self, "queue"));
  v23 = objc_msgSend(v21, "initWithDelegate:queue:", self, v22);
  objc_release(v22);
  v24 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dnsSockets](self, "dnsSockets"));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v24, "setObject:forKeyedSubscript:", v23, v7);
  objc_release(v24);
  v25 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel sentinel](self, "sentinel"));
  objc_msgSend(v23, "setSentinel:", -[DLWSentinel value](v25, "value"));
  objc_release(v25);
  objc_msgSend(v23, "setKeepAlive:", v4);
  objc_msgSend(v23, "connectWithServer:", v6);
  objc_release(v7);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v23);
}