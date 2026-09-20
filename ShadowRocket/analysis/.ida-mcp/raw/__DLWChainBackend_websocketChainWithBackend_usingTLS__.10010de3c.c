// +[DLWChainBackend websocketChainWithBackend:usingTLS:] @ 0x10010de3c size=0x30c
// local variable allocation has failed, the output may be wrong!
id __cdecl +[DLWChainBackend websocketChainWithBackend:usingTLS:](id a1, SEL a2, id a3, bool a4)
{
  _BOOL8 v4; // x20
  id v5; // x21
  DLWChainBackend *v6; // x19
  void *v7; // x22
  void *v8; // x23
  DLWChainBackend *v9; // x19
  DLWServer *v10; // x21
  id v11; // x22
  DLWChainBackend *v12; // x20
  DLWServer *v13; // x21
  DLWBackendDelegate *v14; // x22
  DLWWSBackend *v15; // x20
  DLWWSBackend *v16; // x21
  DLWServer *v17; // x22
  DLWWSBackend *v18; // x21
  DLWTLSBackend *v19; // x21
  DLWServer *v20; // x22
  DLWBackendDelegate *v21; // x23
  DLWTLSBackend *v22; // x21
  DLWLogger *v23; // x20
  DLWServer *v24; // x21
  NSString *v25; // x22
  DLWServer *v26; // x23
  id v27; // x24

  v4 = a4;
  v5 = objc_retain(a3);
  v6 = objc_alloc(&OBJC_CLASS___DLWChainBackend);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "server"));
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "delegate"));
  v9 = -[DLWBackend initWithServer:delegate:](v6, "initWithServer:delegate:", v7, v8);
  objc_release(v8);
  objc_release(v7);
  -[DLWChainBackend setBackend:](v9, "setBackend:", v5);
  objc_msgSend(v5, "setDelegate:", v9);
  objc_release(v5);
  if ( v4
    && (v10 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](v9, "server")),
        v11 = objc_retainAutoreleasedReturnValue(-[DLWServer forward](v10, "forward")),
        objc_release(v11),
        objc_release(v10),
        v11) )
  {
    v12 = objc_alloc(&OBJC_CLASS___DLWChainBackend);
    v13 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](v9, "server"));
    v14 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](v9, "delegate"));
    v15 = -[DLWBackend initWithServer:delegate:](v12, "initWithServer:delegate:", v13, v14);
    objc_release(v14);
    objc_release(v13);
    -[DLWChainBackend setForward:](v9, "setForward:", v15);
    v16 = objc_alloc(&OBJC_CLASS___DLWWSBackend);
    v17 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](v9, "server"));
    v18 = -[DLWWSBackend initWithServer:delegate:](v16, "initWithServer:delegate:", v17, v15);
    -[DLWWSBackend setBackend:](v15, "setBackend:", v18);
    objc_release(v18);
    objc_release(v17);
    v19 = objc_alloc(&OBJC_CLASS___DLWTLSBackend);
    v20 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](v9, "server"));
    v21 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](v15, "delegate"));
    v22 = -[DLWBackend initWithServer:delegate:](v19, "initWithServer:delegate:", v20, v21);
    -[DLWWSBackend setForward:](v15, "setForward:", v22);
    objc_release(v22);
    objc_release(v21);
    objc_release(v20);
  }
  else
  {
    v15 = -[DLWWSBackend initWithBackend:usingTLS:](
            objc_alloc(&OBJC_CLASS___DLWWSBackend),
            "initWithBackend:usingTLS:",
            v9,
            v4);
    -[DLWChainBackend setForward:](v9, "setForward:", v15);
  }
  objc_release(v15);
  if ( byte_100804E10 == 1 )
  {
    v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v24 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](v9, "server"));
    v25 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v24, "uuid"));
    v26 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](v9, "server"));
    v27 = objc_retainAutoreleasedReturnValue(-[DLWServer localizedDescription](v26, "localizedDescription"));
    -[DLWLogger log:format:](v23, "log:format:", 3, CFSTR("backend chain <%@> websocket start => %@"), v25, v27);
    objc_release(v27);
    objc_release(v26);
    objc_release(v25);
    objc_release(v24);
    objc_release(v23);
  }
  return objc_autoreleaseReturnValue(v9);
}