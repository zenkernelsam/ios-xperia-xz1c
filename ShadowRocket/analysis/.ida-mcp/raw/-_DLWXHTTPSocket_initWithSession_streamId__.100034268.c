// -[DLWXHTTPSocket initWithSession:streamId:] @ 0x100034268 size=0x2a0
DLWXHTTPSocket *__cdecl -[DLWXHTTPSocket initWithSession:streamId:](
        DLWXHTTPSocket *self,
        SEL a2,
        id a3,
        unsigned int a4)
{
  id v7; // x19
  DLWXHTTPSocket *v8; // x0
  DLWXHTTPSocket *v9; // x20
  DLWXHTTPConfig *v10; // x0
  DLWXHTTPConfig *config; // x8
  DLWServer *v12; // x0
  DLWServer *server; // x8
  NSString *v14; // x0
  NSString *sessionId; // x8
  OS_dispatch_queue *v16; // x0
  OS_dispatch_queue *queue; // x8
  void *v18; // x21
  void *v19; // x22
  void *v20; // x23
  void *v21; // x21
  void *v22; // x22
  void *v23; // x23
  void *v24; // x21
  void *v25; // x22
  void *v26; // x23
  void *v27; // x21
  void *v28; // x22
  void *v29; // x23
  void *v30; // x21
  void *v31; // x22
  objc_super v33; // [xsp+0h] [xbp-40h] BYREF

  v7 = objc_retain(a3);
  v33.receiver = self;
  v33.super_class = (Class)&OBJC_CLASS___DLWXHTTPSocket;
  v8 = -[DLWXHTTPSocket init](&v33, "init");
  v9 = v8;
  if ( v8 )
  {
    v8->_streamId = a4;
    objc_storeStrong((id *)&v8->_session, a3);
    v9->_startTime = CFAbsoluteTimeGetCurrent();
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "config"));
    config = v9->_config;
    v9->_config = v10;
    objc_release(config);
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "server"));
    server = v9->_server;
    v9->_server = v12;
    objc_release(server);
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "sessionId"));
    sessionId = v9->_sessionId;
    v9->_sessionId = v14;
    objc_release(sessionId);
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "queue"));
    queue = v9->_queue;
    v9->_queue = v16;
    objc_release(queue);
    if ( !a4 )
    {
      v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "config"));
      v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v18, "xmux"));
      v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "maxConcurrency"));
      v9->_maxConcurrency = (unsigned __int16)objc_msgSend(v20, "rand");
      objc_release(v20);
      objc_release(v19);
      objc_release(v18);
      v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "config"));
      v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v21, "xmux"));
      v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v22, "cMaxReuseTimes"));
      v9->_cMaxReuseTimes = (unsigned int)objc_msgSend(v23, "rand");
      objc_release(v23);
      objc_release(v22);
      objc_release(v21);
      v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "config"));
      v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v24, "xmux"));
      v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v25, "hMaxRequestTimes"));
      v9->_hMaxRequestTimes = (unsigned __int16)objc_msgSend(v26, "rand");
      objc_release(v26);
      objc_release(v25);
      objc_release(v24);
      v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "config"));
      v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v27, "xmux"));
      v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v28, "hMaxReusableSecs"));
      v9->_hMaxReusableSecs = (unsigned __int16)objc_msgSend(v29, "rand");
      objc_release(v29);
      objc_release(v28);
      objc_release(v27);
    }
    v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "config"));
    v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v30, "scMinPostsIntervalMs"));
    v9->_scMinPostsIntervalMs = (unsigned int)objc_msgSend(v31, "rand");
    objc_release(v31);
    objc_release(v30);
  }
  objc_release(v7);
  return v9;
}