// +[DLWBackend backendWithServer:delegate:depth:] @ 0x1000ac6ac size=0x294
id __cdecl +[DLWBackend backendWithServer:delegate:depth:](id a1, SEL a2, id a3, id a4, signed __int64 a5)
{
  id v7; // x19
  id v8; // x20
  DLWLogger *v9; // x22
  void *v10; // x23
  DLWLogger *v11; // x0
  __int64 v12; // x0
  void *v13; // x22
  void *v14; // x23
  objc_class *v15; // x22
  void *v16; // x0
  void *v17; // x23
  DLWChainBackend *v18; // x21
  void *v19; // x0
  DLWLogger *v20; // x21
  void *v22; // x22
  DLWChainBackend *v23; // x0
  void *v24; // x22
  unsigned __int8 v25; // [xsp+1Fh] [xbp-31h] BYREF

  v7 = objc_retain(a3);
  v8 = objc_retain(a4);
  if ( a5 >= 9 )
  {
    if ( byte_100804E10 == 1 )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "uuid"));
      -[DLWLogger log:format:](
        v9,
        "log:format:",
        1,
        CFSTR("backend recursion limit reached for server => %@ depth => %ld"),
        v10,
        a5);
      objc_release(v10);
      v11 = v9;
LABEL_13:
      objc_release(v11);
    }
LABEL_14:
    v18 = 0;
    goto LABEL_15;
  }
  if ( !v7 || (v12 = objc_opt_class(&OBJC_CLASS___DLWServer), (objc_opt_isKindOfClass(v7, v12) & 1) == 0) )
  {
    if ( byte_100804E10 != 1 )
      goto LABEL_14;
    v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v20, "log:format:", 1, CFSTR("backend server not found."));
LABEL_12:
    v11 = v20;
    goto LABEL_13;
  }
  v13 = (void *)qword_100801548;
  v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "type"));
  v15 = (objc_class *)objc_msgSend(v13, "objectForKeyedSubscript:", v14);
  objc_release(v14);
  if ( !v15 )
  {
    if ( byte_100804E10 != 1 )
      goto LABEL_14;
    v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "type"));
    -[DLWLogger log:format:](v20, "log:format:", 3, CFSTR("backend type %@ is not support."), v24);
    objc_release(v24);
    goto LABEL_12;
  }
  if ( ((unsigned int)objc_msgSend(v8, "isMemberOfClass:", objc_opt_class(&OBJC_CLASS___DLWChainBackend)) & 1) != 0
    || (v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "forward"))) == 0 )
  {
    v22 = objc_msgSend(objc_alloc(v15), "initWithServer:delegate:", v7, v8);
    v25 = 0;
    if ( (unsigned int)objc_msgSend(v7, "supportsWebsocketTLS:", &v25) )
      v23 = (DLWChainBackend *)objc_retainAutoreleasedReturnValue(
                                 +[DLWChainBackend websocketChainWithBackend:usingTLS:](
                                   &OBJC_CLASS___DLWChainBackend,
                                   "websocketChainWithBackend:usingTLS:",
                                   v22,
                                   v25));
    else
      v23 = objc_retain(v22);
    v18 = v23;
    v19 = v22;
  }
  else
  {
    v17 = v16;
    v18 = -[DLWChainBackend initWithServer:forward:delegate:depth:](
            objc_alloc(&OBJC_CLASS___DLWChainBackend),
            "initWithServer:forward:delegate:depth:",
            v7,
            v16,
            v8,
            a5);
    v19 = v17;
  }
  objc_release(v19);
LABEL_15:
  objc_release(v8);
  objc_release(v7);
  return objc_autoreleaseReturnValue(v18);
}