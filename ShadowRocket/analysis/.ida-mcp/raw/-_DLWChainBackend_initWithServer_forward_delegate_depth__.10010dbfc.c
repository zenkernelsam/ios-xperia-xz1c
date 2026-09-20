// -[DLWChainBackend initWithServer:forward:delegate:depth:] @ 0x10010dbfc size=0x240
DLWChainBackend *__cdecl -[DLWChainBackend initWithServer:forward:delegate:depth:](
        DLWChainBackend *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        signed __int64 a6)
{
  id v10; // x19
  id v11; // x20
  id v12; // x21
  DLWChainBackend *v13; // x22
  DLWLogger *v14; // x24
  void *v15; // x25
  void *v16; // x26
  void *v17; // x27
  void *v18; // x28
  void *v19; // x23
  void *v20; // x0
  unsigned int v21; // w23
  DLWBackend *v22; // x24
  DLWChainBackend *v23; // x0
  DLWChainBackend *v24; // x23
  signed __int64 v26; // [xsp+28h] [xbp-68h]
  objc_super v27; // [xsp+30h] [xbp-60h] BYREF

  v10 = objc_retain(a3);
  v11 = objc_retain(a4);
  v12 = objc_retain(a5);
  v27.receiver = self;
  v27.super_class = (Class)&OBJC_CLASS___DLWChainBackend;
  v13 = -[DLWBackend initWithServer:delegate:](&v27, "initWithServer:delegate:", v10, v12);
  if ( v13 )
  {
    if ( byte_100804E10 == 1 )
    {
      v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "uuid"));
      v26 = a6;
      v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "host"));
      v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "port"));
      v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "host"));
      v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "port"));
      -[DLWLogger log:format:](
        v14,
        "log:format:",
        3,
        CFSTR("backend chain <%@> proxy start => %@:%@ <--> %@:%@"),
        v15,
        v16,
        v17,
        v18,
        v19);
      objc_release(v19);
      objc_release(v18);
      objc_release(v17);
      v20 = v16;
      a6 = v26;
      objc_release(v20);
      objc_release(v15);
      objc_release(v14);
    }
    v21 = (unsigned int)objc_msgSend(v10, "needsTLSWrapBackend");
    v22 = objc_retainAutoreleasedReturnValue(+[DLWBackend backendWithServer:delegate:](&OBJC_CLASS___DLWBackend, "backendWithServer:delegate:", v10, v13));
    -[DLWChainBackend setBackend:](v13, "setBackend:", v22);
    objc_release(v22);
    if ( v21 )
      v23 = -[DLWChainBackend initWithTLSServer:forward:delegate:depth:](
              objc_alloc(&OBJC_CLASS___DLWChainBackend),
              "initWithTLSServer:forward:delegate:depth:",
              v10,
              v11,
              v12,
              a6);
    else
      v23 = objc_retainAutoreleasedReturnValue(
              +[DLWBackend backendWithServer:delegate:depth:](
                &OBJC_CLASS___DLWBackend,
                "backendWithServer:delegate:depth:",
                v11,
                v12,
                a6 + 1));
    v24 = v23;
    -[DLWChainBackend setForward:](v13, "setForward:", v23);
    objc_release(v24);
  }
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
  return v13;
}