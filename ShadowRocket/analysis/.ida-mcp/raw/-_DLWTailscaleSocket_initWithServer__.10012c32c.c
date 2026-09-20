// -[DLWTailscaleSocket initWithServer:] @ 0x10012c32c
DLWTailscaleSocket *__cdecl -[DLWTailscaleSocket initWithServer:](DLWTailscaleSocket *self, SEL a2, id a3)
{
  id v5; // x19
  DLWTailscaleSocket *v6; // x0
  DLWTailscaleSocket *v7; // x20
  DLWServer *v8; // x22
  NSString *v9; // x23
  NSCharacterSet *v10; // x24
  __CFString *v11; // x21
  NSURL *v12; // x22
  NSString *v13; // x24
  NSString *v14; // x23
  __CFString *v15; // x24
  NSURL *v16; // x25
  NSString *v17; // x21
  NSString *v18; // x26
  DLWServer *v19; // x24
  NSString *v20; // x0
  NSString *authKey; // x8
  DLWServer *v22; // x25
  NSString *v23; // x26
  __int64 v24; // x0
  NSCharacterSet *v25; // x24
  NSString *v26; // x27
  char *v27; // x24
  char *v28; // x28
  NSString *v29; // x24
  NSString *v30; // x0
  NSString *v31; // x24
  NSString *exitNode; // x0
  NSString *v33; // x25
  NSString *controlURL; // x1
  unsigned int v35; // w0
  __CFString *v36; // x1
  NSString *controlHost; // x24
  NSNumber *v38; // x25
  NSString *v39; // x26
  NSNumber *v40; // x24
  NSString *v41; // x25
  NSString *v42; // x26
  NSString *v43; // x0
  NSString *v44; // x27
  NSString *controlAuthority; // x0
  NSNumber *v46; // x0
  NSNumber *v47; // x25
  NSNumber *v48; // x26
  char *v49; // x24
  NSMutableData *v50; // x0
  NSMutableData *controlHTTPBuffer; // x8
  NSMutableData *v52; // x0
  NSMutableData *controlPlaintextBuffer; // x8
  NSMutableDictionary *v54; // x0
  NSMutableDictionary *tcpConnections; // x8
  NSMutableArray *v56; // x0
  NSMutableArray *retiredSubnetRouteSnapshots; // x8
  objc_super v59; // [xsp+20h] [xbp-60h] BYREF

  v5 = objc_retain(a3);
  v59.receiver = self;
  v59.super_class = (Class)&OBJC_CLASS___DLWTailscaleSocket;
  v6 = -[DLWLowSocket initWithServer:](&v59, "initWithServer:", v5);
  v7 = v6;
  if ( v6 )
  {
    objc_storeStrong((id *)&v6->_retainedServer, a3);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](v7, "server"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v8, "host"));
    v10 = objc_retainAutoreleasedReturnValue(
            +[NSCharacterSet whitespaceAndNewlineCharacterSet](
              &OBJC_CLASS___NSCharacterSet,
              "whitespaceAndNewlineCharacterSet"));
    v11 = objc_retainAutoreleasedReturnValue(-[NSString stringByTrimmingCharactersInSet:](v9, "stringByTrimmingCharactersInSet:", v10));
    objc_release(v10);
    objc_release(v9);
    objc_release(v8);
    if ( !-[__CFString length](v11, "length") )
    {
      objc_release(v11);
      v11 = CFSTR("https://controlplane.tailscale.com");
    }
    v12 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", v11));
    v13 = objc_retainAutoreleasedReturnValue(-[NSURL scheme](v12, "scheme"));
    v14 = objc_retainAutoreleasedReturnValue(-[NSString lowercaseString](v13, "lowercaseString"));
    objc_release(v13);
    if ( !-[NSString isEqualToString:](v14, "isEqualToString:", CFSTR("http"))
      && !-[NSString isEqualToString:](v14, "isEqualToString:", CFSTR("https")) )
    {
      v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(CFSTR("https://"), "stringByAppendingString:", v11));
      objc_release(v11);
      v16 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", v15));
      objc_release(v12);
      v17 = objc_retainAutoreleasedReturnValue(-[NSURL scheme](v16, "scheme"));
      v18 = objc_retainAutoreleasedReturnValue(-[NSString lowercaseString](v17, "lowercaseString"));
      objc_release(v14);
      objc_release(v17);
      v11 = v15;
      v12 = v16;
      v14 = v18;
    }
    objc_storeStrong((id *)&v7->_controlURL, v11);
    v19 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](v7, "server"));
    v20 = objc_retainAutoreleasedReturnValue(-[DLWServer password](v19, "password"));
    authKey = v7->_authKey;
    v7->_authKey = v20;
    objc_release(authKey);
    objc_release(v19);
    v22 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](v7, "server"));
    v23 = objc_retain(objc_retainAutoreleasedReturnValue(-[DLWServer path](v22, "path")));
    v24 = objc_opt_class(&OBJC_CLASS___NSString);
    if ( (objc_opt_isKindOfClass(v23, v24) & 1) != 0 )
    {
      v25 = objc_retainAutoreleasedReturnValue(
              +[NSCharacterSet whitespaceAndNewlineCharacterSet](
                &OBJC_CLASS___NSCharacterSet,
                "whitespaceAndNewlineCharacterSet"));
      v26 = objc_retainAutoreleasedReturnValue(-[NSString stringByTrimmingCharactersInSet:](v23, "stringByTrimmingCharactersInSet:", v25));
      objc_release(v23);
      objc_release(v25);
      v27 = -[NSString length](v26, "length");
      do
      {
        v28 = v27;
        if ( !v27 )
          break;
        --v27;
      }
      while ( -[NSString characterAtIndex:](v26, "characterAtIndex:", v28 - 1) == 46 );
      if ( (char *)-[NSString length](v26, "length") != v28 )
      {
        v29 = objc_retainAutoreleasedReturnValue(-[NSString substringToIndex:](v26, "substringToIndex:", v28));
        objc_release(v26);
        v26 = v29;
      }
      if ( -[NSString length](v26, "length") )
        v30 = v26;
      else
        v30 = 0;
      v31 = objc_retain(v30);
    }
    else
    {
      v31 = 0;
      v26 = v23;
    }
    objc_release(v26);
    exitNode = v7->_exitNode;
    v7->_exitNode = v31;
    objc_release(exitNode);
    objc_release(v23);
    objc_release(v22);
    v33 = objc_retainAutoreleasedReturnValue(-[NSURL host](v12, "host"));
    controlURL = v33;
    if ( !v33 )
      controlURL = v7->_controlURL;
    objc_storeStrong((id *)&v7->_controlHost, controlURL);
    objc_release(v33);
    v35 = -[NSString isEqualToString:](v14, "isEqualToString:", CFSTR("https"));
    v7->_controlUsesTLS = v35;
    if ( v35 )
      v36 = CFSTR("https");
    else
      v36 = CFSTR("http");
    objc_storeStrong((id *)&v7->_controlScheme, v36);
    controlHost = v7->_controlHost;
    v38 = objc_retainAutoreleasedReturnValue(-[NSURL port](v12, "port"));
    v39 = objc_retain(controlHost);
    v40 = objc_retain(v38);
    v41 = objc_retain(v39);
    v42 = v41;
    if ( -[NSString rangeOfString:](v41, "rangeOfString:", CFSTR(":")) != (void *)0x7FFFFFFFFFFFFFFFLL )
    {
      v42 = v41;
      if ( !-[NSString hasPrefix:](v41, "hasPrefix:", CFSTR("[")) )
      {
        v42 = v41;
        if ( !-[NSString hasSuffix:](v41, "hasSuffix:", CFSTR("]")) )
        {
          v42 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("[%@]"), v41));
          objc_release(v41);
        }
      }
    }
    if ( v40 )
      v43 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%@"), v42, v40));
    else
      v43 = objc_retain(v42);
    v44 = v43;
    objc_release(v42);
    objc_release(v40);
    objc_release(v41);
    controlAuthority = v7->_controlAuthority;
    v7->_controlAuthority = v44;
    objc_release(controlAuthority);
    objc_release(v40);
    v46 = objc_retainAutoreleasedReturnValue(-[NSURL port](v12, "port"));
    if ( !v46
      || (v47 = v46,
          v48 = objc_retainAutoreleasedReturnValue(-[NSURL port](v12, "port")),
          v49 = -[NSNumber unsignedIntegerValue](v48, "unsignedIntegerValue"),
          objc_release(v48),
          objc_release(v47),
          (unsigned __int64)(v49 - 1) > 0xFFFE) )
    {
      if ( v7->_controlUsesTLS )
        LOWORD(v49) = 443;
      else
        LOWORD(v49) = 80;
    }
    v7->_controlPort = (unsigned __int16)v49;
    v50 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
    controlHTTPBuffer = v7->_controlHTTPBuffer;
    v7->_controlHTTPBuffer = v50;
    objc_release(controlHTTPBuffer);
    v52 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
    controlPlaintextBuffer = v7->_controlPlaintextBuffer;
    v7->_controlPlaintextBuffer = v52;
    objc_release(controlPlaintextBuffer);
    v54 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
    tcpConnections = v7->_tcpConnections;
    v7->_tcpConnections = v54;
    objc_release(tcpConnections);
    objc_storeStrong((id *)&v7->_magicDNSRecords, __NSDictionary0__);
    v7->_sessionGeneration = 0;
    v7->_sessionActive = 0;
    v7->_tailscaleRunning = 0;
    v7->_lwipRoutingReady = 0;
    v7->_exitNodeRoutingReady = 0;
    v7->_initialNetmapReady = 0;
    v7->_routeSelectionReady = 0;
    v7->_subnetRouteSnapshot = 0;
    v7->_subnetRouteSnapshotReaders = 0;
    v56 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    retiredSubnetRouteSnapshots = v7->_retiredSubnetRouteSnapshots;
    v7->_retiredSubnetRouteSnapshots = v56;
    objc_release(retiredSubnetRouteSnapshots);
    v7->_nextConnId = 10;
    v7->_udp4Sock = -1;
    v7->_udp4SocketGeneration = 0;
    v7->_udp6Sock = -1;
    v7->_udp6SocketGeneration = 0;
    v7->_registerStream.kind = 1;
    v7->_registerStream.stream_id = -1;
    v7->_mapStream.kind = 2;
    v7->_mapStream.stream_id = -1;
    v7->_mapPhase = 0;
    objc_release(v14);
    objc_release(v12);
    objc_release(v11);
  }
  objc_release(v5);
  return v7;
}
