// -[DLWXHTTP3Socket start] @ 0x1001c6b2c
bool __cdecl -[DLWXHTTP3Socket start](DLWXHTTP3Socket *self, SEL a2)
{
  DLWXHTTPSession *v3; // x19
  DLWDispatchUDPSocket *v4; // x21
  OS_dispatch_queue *v5; // x22
  DLWDispatchUDPSocket *v6; // x21
  DLWDispatchUDPSocket *v7; // x21
  unsigned int v8; // w23
  unsigned __int8 v9; // w22
  DLWLogger *v10; // x21
  NSString *v11; // x22
  DLWDispatchUDPSocket *v12; // x21
  DLWXHTTPConfig *v13; // x21
  DLWXHTTPConfig *v14; // x22
  unsigned __int8 v15; // w23
  DLWXHTTP3Socket *v16; // x21
  DLWXHTTPSession *v17; // x22
  DLWXHTTP3Socket *v18; // x21
  DLWXHTTP3Socket *v19; // x21
  DLWXHTTP3Socket *v20; // x21
  NSMutableDictionary *v21; // x21
  DLWXHTTP3Socket *v22; // x22

  v3 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
  -[DLWXHTTP3Socket cleanup](self, "cleanup");
  -[DLWXHTTPSocket setSession:](self, "setSession:", v3);
  -[DLWXHTTPSocket setClosed:](self, "setClosed:", 0);
  -[DLWXHTTP3Socket setLastIngressActive:](self, "setLastIngressActive:", CFAbsoluteTimeGetCurrent());
  v4 = objc_alloc(&OBJC_CLASS___DLWDispatchUDPSocket);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket queue](self, "queue"));
  v6 = -[DLWDispatchUDPSocket initWithDelegate:queue:](v4, "initWithDelegate:queue:", self, v5);
  -[DLWXHTTP3Socket setSocket:](self, "setSocket:", v6);
  objc_release(v6);
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket socket](self, "socket"));
  v8 = -[DLWDispatchUDPSocket createSocket](v7, "createSocket");
  objc_release(v7);
  v9 = 0;
  if ( v8 )
  {
    if ( byte_100804E10 == 1 )
    {
      v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v11 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v10, "log:format:", 3, CFSTR("xhttp h3 session <%@> did start"), v11);
      objc_release(v11);
      objc_release(v10);
    }
    -[DLWXHTTP3Socket setupTimer](self, "setupTimer");
    -[DLWXHTTP3Socket setupQuic](self, "setupQuic");
    -[DLWXHTTP3Socket flushEgress](self, "flushEgress");
    v12 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket socket](self, "socket"));
    -[DLWDispatchUDPSocket setupReadWriteEvent](v12, "setupReadWriteEvent");
    objc_release(v12);
    if ( -[DLWXHTTP3Socket downloadSide](self, "downloadSide") )
      goto LABEL_5;
    v13 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    if ( -[DLWXHTTPConfig hasDownloadEndpoint](v13, "hasDownloadEndpoint") )
    {
      v14 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
      v15 = -[DLWXHTTPConfig isStreamOne](v14, "isStreamOne");
      objc_release(v14);
      objc_release(v13);
      if ( (v15 & 1) != 0 )
      {
LABEL_5:
        v9 = 1;
        goto LABEL_11;
      }
      v16 = objc_alloc(&OBJC_CLASS___DLWXHTTP3Socket);
      v17 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
      v18 = -[DLWXHTTP3Socket initWithSession:](v16, "initWithSession:", v17);
      -[DLWXHTTP3Socket setDownloadSocket:](self, "setDownloadSocket:", v18);
      objc_release(v18);
      objc_release(v17);
      v19 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket downloadSocket](self, "downloadSocket"));
      -[DLWXHTTP3Socket setDownloadSide:](v19, "setDownloadSide:", 1);
      objc_release(v19);
      v20 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket downloadSocket](self, "downloadSocket"));
      -[DLWXHTTP3Socket setParentSocket:](v20, "setParentSocket:", self);
      objc_release(v20);
      v21 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket map](self, "map"));
      v22 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket downloadSocket](self, "downloadSocket"));
      -[DLWXHTTP3Socket setMap:](v22, "setMap:", v21);
      objc_release(v22);
      objc_release(v21);
      v13 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket downloadSocket](self, "downloadSocket"));
      v9 = (unsigned __int8)-[DLWXHTTPConfig start](v13, "start");
    }
    else
    {
      v9 = 1;
    }
    objc_release(v13);
  }
LABEL_11:
  objc_release(v3);
  return v9;
}
