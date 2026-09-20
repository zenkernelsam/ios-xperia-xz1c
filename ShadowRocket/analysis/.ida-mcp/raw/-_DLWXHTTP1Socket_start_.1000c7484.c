// -[DLWXHTTP1Socket start] @ 0x1000c7484
bool __cdecl -[DLWXHTTP1Socket start](DLWXHTTP1Socket *self, SEL a2)
{
  DLWChainSocket *v3; // x20
  OS_dispatch_queue *v4; // x21
  OS_dispatch_queue *v5; // x22
  DLWChainSocket *v6; // x0
  DLWChainSocket *upload; // x8
  DLWChainSocket *v8; // x20
  DLWXHTTPSession *v9; // x21
  id v10; // x22
  DLWServer *v11; // x23
  unsigned int v12; // w24
  id v13; // x20
  DLWXHTTPConfig *v14; // x21
  unsigned __int8 v15; // w22
  DLWChainSocket *v16; // x21
  OS_dispatch_queue *v17; // x22
  OS_dispatch_queue *v18; // x23
  DLWChainSocket *v19; // x0
  DLWChainSocket *download; // x8
  DLWChainSocket *v21; // x24
  DLWXHTTPSession *v22; // x21
  NSData *v23; // x22
  NSData *v24; // x25
  DLWServer *v25; // x27
  unsigned int v26; // w24
  id v27; // x26
  DLWDispatchTimer *v28; // x22
  OS_dispatch_queue *v29; // x21
  DLWDispatchTimer *v30; // x22
  DLWDispatchTimer *v31; // x19
  bool v32; // w19
  void **v34; // [xsp+0h] [xbp-90h] BYREF
  __int64 v35; // [xsp+8h] [xbp-88h]
  __int64 (__fastcall *v36)(); // [xsp+10h] [xbp-80h]
  void *v37; // [xsp+18h] [xbp-78h]
  id v38; // [xsp+20h] [xbp-70h] BYREF
  id location; // [xsp+28h] [xbp-68h] BYREF
  id v40; // [xsp+30h] [xbp-60h] BYREF
  id v41; // [xsp+38h] [xbp-58h] BYREF

  v3 = objc_alloc(&OBJC_CLASS___DLWChainSocket);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket queue](self, "queue"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket queue](self, "queue"));
  v6 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
         v3,
         "initWithDelegate:delegateQueue:socketQueue:",
         self,
         v4,
         v5);
  upload = self->_upload;
  self->_upload = v6;
  objc_release(upload);
  objc_release(v5);
  objc_release(v4);
  v8 = self->_upload;
  v9 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession address](v9, "address"));
  v11 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket server](self, "server"));
  v41 = 0;
  v12 = -[DLWChainSocket connectToAddress:server:withTimeout:error:](
          v8,
          "connectToAddress:server:withTimeout:error:",
          v10,
          v11,
          &v41,
          5.0);
  v13 = objc_retain(v41);
  objc_release(v11);
  objc_release(v10);
  objc_release(v9);
  if ( v12 )
  {
    v14 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v15 = -[DLWXHTTPConfig isStreamOne](v14, "isStreamOne");
    objc_release(v14);
    if ( (v15 & 1) == 0 )
    {
      v16 = objc_alloc(&OBJC_CLASS___DLWChainSocket);
      v17 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket queue](self, "queue"));
      v18 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket queue](self, "queue"));
      v19 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
              v16,
              "initWithDelegate:delegateQueue:socketQueue:",
              self,
              v17,
              v18);
      download = self->_download;
      self->_download = v19;
      objc_release(download);
      objc_release(v18);
      objc_release(v17);
      v21 = self->_download;
      v22 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
      v23 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession downloadAddress](v22, "downloadAddress"));
      v24 = v23;
      if ( !v23 )
      {
        v18 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
        v24 = objc_retainAutoreleasedReturnValue(-[OS_dispatch_queue address](v18, "address"));
      }
      v25 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket server](self, "server"));
      v40 = v13;
      v26 = -[DLWChainSocket connectToAddress:server:withTimeout:error:](
              v21,
              "connectToAddress:server:withTimeout:error:",
              v24,
              v25,
              &v40,
              5.0);
      v27 = objc_retain(v40);
      objc_release(v13);
      objc_release(v25);
      if ( !v23 )
      {
        objc_release(v24);
        objc_release(v18);
      }
      objc_release(v23);
      objc_release(v22);
      if ( !v26 )
      {
        v32 = 0;
        v13 = v27;
        goto LABEL_11;
      }
      v13 = v27;
    }
    objc_initWeak(&location, self);
    v28 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
    v29 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket queue](self, "queue"));
    v34 = _NSConcreteStackBlock;
    v35 = 3254779904LL;
    v36 = sub_1000C7840;
    v37 = &unk_100718478;
    objc_copyWeak(&v38, &location);
    v30 = -[DLWDispatchTimer initWithQueue:eventHandler:](v28, "initWithQueue:eventHandler:", v29, &v34);
    -[DLWXHTTP1Socket setTimer:](self, "setTimer:", v30, v34, v35, v36, v37);
    objc_release(v30);
    objc_release(v29);
    v31 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket timer](self, "timer"));
    -[DLWDispatchTimer resume](v31, "resume");
    objc_release(v31);
    objc_destroyWeak(&v38);
    objc_destroyWeak(&location);
    v32 = 1;
  }
  else
  {
    v32 = 0;
  }
LABEL_11:
  objc_release(v13);
  return v32;
}
