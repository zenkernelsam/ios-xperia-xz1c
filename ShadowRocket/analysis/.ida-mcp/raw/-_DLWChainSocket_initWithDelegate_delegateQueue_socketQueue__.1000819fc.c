// -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:] @ 0x1000819fc size=0x1d8
DLWChainSocket *__cdecl -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
        DLWChainSocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x21
  DLWChainSocket *v11; // x22
  id v12; // x24
  void *v13; // x23
  unsigned __int8 v14; // w24
  id v15; // x2
  NSMutableDictionary *v16; // x24
  DLWTcpSocket *v17; // x24
  OS_dispatch_queue *v18; // x25
  DLWTcpSocket *v19; // x24
  objc_super v21; // [xsp+0h] [xbp-50h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  v21.receiver = self;
  v21.super_class = (Class)&OBJC_CLASS___DLWChainSocket;
  v11 = -[DLWChainSocket init](&v21, "init");
  if ( v11 )
  {
    v12 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "tlsLibrary"));
    objc_release(v12);
    if ( (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("Network")) )
    {
      -[DLWChainSocket setType:](v11, "setType:", 1);
    }
    else
    {
      v14 = (unsigned __int8)objc_msgSend(v13, "isEqualToString:", CFSTR("SecureTransport"));
      -[DLWChainSocket setType:](v11, "setType:", 0);
      if ( (v14 & 1) == 0 )
        -[DLWChainSocket setPreferOpenSSL:](v11, "setPreferOpenSSL:", 1);
    }
    -[DLWChainSocket setLastDelegate:](v11, "setLastDelegate:", v8);
    if ( v10 )
      v15 = v10;
    else
      v15 = v9;
    -[DLWChainSocket setReleaseQueue:](v11, "setReleaseQueue:", v15);
    v16 = objc_retainAutoreleasedReturnValue(
            +[NSMutableDictionary dictionaryWithCapacity:](
              &OBJC_CLASS___NSMutableDictionary,
              "dictionaryWithCapacity:",
              2));
    -[DLWChainSocket setSockets:](v11, "setSockets:", v16);
    objc_release(v16);
    v17 = objc_alloc(&OBJC_CLASS___DLWTcpSocket);
    v18 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket releaseQueue](v11, "releaseQueue"));
    v19 = -[DLWTcpSocket initWithDelegate:delegateQueue:socketQueue:](
            v17,
            "initWithDelegate:delegateQueue:socketQueue:",
            v8,
            v9,
            v18);
    -[DLWChainSocket setSocket:](v11, "setSocket:", v19);
    objc_release(v19);
    objc_release(v18);
    objc_release(v13);
  }
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  return v11;
}