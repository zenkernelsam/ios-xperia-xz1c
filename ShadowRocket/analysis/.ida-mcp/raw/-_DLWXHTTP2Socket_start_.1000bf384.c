// -[DLWXHTTP2Socket start] @ 0x1000bf384
bool __cdecl -[DLWXHTTP2Socket start](DLWXHTTP2Socket *self, SEL a2)
{
  unsigned __int8 v3; // w19
  DLWChainSocket *v4; // x20
  OS_dispatch_queue *v5; // x21
  OS_dispatch_queue *v6; // x22
  DLWChainSocket *v7; // x20
  DLWXHTTPSession *v8; // x0
  DLWXHTTPSession *v9; // x21
  NSData *v10; // x0
  NSData *v11; // x22
  NSData *v12; // x20
  DLWXHTTPSession *v13; // x23
  DLWChainSocket *v14; // x21
  DLWServer *v15; // x22
  unsigned int v16; // w23
  DLWXHTTPConfig *v17; // x21
  DLWXHTTPConfig *v18; // x22
  unsigned __int8 v19; // w23
  DLWXHTTP2Socket *v20; // x21
  DLWXHTTPSession *v21; // x22
  DLWXHTTP2Socket *v22; // x21
  DLWXHTTP2Socket *v23; // x21
  DLWXHTTP2Socket *v24; // x21
  NSMutableDictionary *v25; // x21
  DLWXHTTP2Socket *v26; // x22

  if ( !-[DLWXHTTPSocket closed](self, "closed") )
  {
    v4 = objc_alloc(&OBJC_CLASS___DLWChainSocket);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket queue](self, "queue"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket queue](self, "queue"));
    v7 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
           v4,
           "initWithDelegate:delegateQueue:socketQueue:",
           self,
           v5,
           v6);
    -[DLWXHTTP2Socket setSocket:](self, "setSocket:", v7);
    objc_release(v7);
    objc_release(v6);
    objc_release(v5);
    LODWORD(v7) = -[DLWXHTTP2Socket downloadSide](self, "downloadSide");
    v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
    v9 = v8;
    if ( (_DWORD)v7 )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession downloadAddress](v8, "downloadAddress"));
      v11 = v10;
      if ( v10 )
      {
        v12 = objc_retain(v10);
      }
      else
      {
        v13 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
        v12 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWMuxSession address](v13, "address"));
        objc_release(v13);
      }
      objc_release(v11);
    }
    else
    {
      v12 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWMuxSession address](v8, "address"));
    }
    objc_release(v9);
    v14 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket socket](self, "socket"));
    v15 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket server](self, "server"));
    v16 = -[DLWChainSocket connectToAddress:server:withTimeout:error:](
            v14,
            "connectToAddress:server:withTimeout:error:",
            v12,
            v15,
            0,
            5.0);
    objc_release(v15);
    objc_release(v14);
    if ( !v16 )
    {
      v3 = 0;
      goto LABEL_18;
    }
    if ( -[DLWXHTTP2Socket downloadSide](self, "downloadSide") )
    {
LABEL_11:
      v3 = 1;
LABEL_18:
      objc_release(v12);
      return v3;
    }
    v17 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    if ( -[DLWXHTTPConfig hasDownloadEndpoint](v17, "hasDownloadEndpoint") )
    {
      v18 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
      v19 = -[DLWXHTTPConfig isStreamOne](v18, "isStreamOne");
      objc_release(v18);
      objc_release(v17);
      if ( (v19 & 1) != 0 )
        goto LABEL_11;
      v20 = objc_alloc(&OBJC_CLASS___DLWXHTTP2Socket);
      v21 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
      v22 = -[DLWXHTTP2Socket initWithSession:](v20, "initWithSession:", v21);
      -[DLWXHTTP2Socket setDownloadSocket:](self, "setDownloadSocket:", v22);
      objc_release(v22);
      objc_release(v21);
      v23 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket downloadSocket](self, "downloadSocket"));
      -[DLWXHTTP2Socket setDownloadSide:](v23, "setDownloadSide:", 1);
      objc_release(v23);
      v24 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket downloadSocket](self, "downloadSocket"));
      -[DLWXHTTP2Socket setParentSocket:](v24, "setParentSocket:", self);
      objc_release(v24);
      v25 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket map](self, "map"));
      v26 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket downloadSocket](self, "downloadSocket"));
      -[DLWXHTTP2Socket setMap:](v26, "setMap:", v25);
      objc_release(v26);
      objc_release(v25);
      v17 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket downloadSocket](self, "downloadSocket"));
      v3 = (unsigned __int8)-[DLWXHTTPConfig start](v17, "start");
    }
    else
    {
      v3 = 1;
    }
    objc_release(v17);
    goto LABEL_18;
  }
  return 0;
}
