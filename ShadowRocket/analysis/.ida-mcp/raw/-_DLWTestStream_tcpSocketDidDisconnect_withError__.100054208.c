// -[DLWTestStream tcpSocketDidDisconnect:withError:] @ 0x100054208
void __cdecl -[DLWTestStream tcpSocketDidDisconnect:withError:](DLWTestStream *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x21
  DLWLogger *v8; // x22
  NSString *v9; // x0
  NSString *v10; // x23
  void *v11; // x24
  void *v12; // x25
  void *v13; // x26
  DLWServer *v14; // x22
  DLWChainSocket *v15; // x22
  DLWChainSocket *v16; // x22
  DLWChainSocket *v17; // x22
  const __CFString *v18; // x0
  __CFString *v19; // x22
  const __CFString *v20; // x2

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWTestStream info](self, "info"));
    v10 = v9;
    if ( v7 )
    {
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "localizedDescription"));
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "localizedFailureReason"));
      if ( v12 )
      {
        v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "localizedFailureReason"));
        -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("%@ disconnect error => %@ reason => %@"), v10, v11, v13);
        objc_release(v13);
      }
      else
      {
        -[DLWLogger log:format:](
          v8,
          "log:format:",
          3,
          CFSTR("%@ disconnect error => %@ reason => %@"),
          v10,
          v11,
          CFSTR("none"));
      }
      objc_release(v12);
      objc_release(v11);
    }
    else
    {
      -[DLWLogger log:format:](
        v8,
        "log:format:",
        3,
        CFSTR("%@ disconnect error => %@ reason => %@"),
        v9,
        CFSTR("none"),
        CFSTR("none"));
    }
    objc_release(v10);
    objc_release(v8);
  }
  if ( v7 )
  {
    v14 = objc_retainAutoreleasedReturnValue(-[DLWTestStream server](self, "server"));
    -[DLWServer setFails:](v14, "setFails:", (unsigned int)-[DLWServer fails](v14, "fails") + 1);
    objc_release(v14);
  }
  v15 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
  objc_release(v15);
  if ( v15 )
  {
    v16 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
    -[DLWChainSocket setDelegate:](v16, "setDelegate:", 0);
    objc_release(v16);
    v17 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
    -[DLWChainSocket removeSocket:](v17, "removeSocket:", v6);
    objc_release(v17);
    -[DLWBaseStream setRemote:](self, "setRemote:", 0);
  }
  v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "localizedDescription"));
  v19 = (__CFString *)v18;
  if ( v18 )
    v20 = v18;
  else
    v20 = CFSTR("socket disconnect");
  -[DLWTestStream closeWithReason:](self, "closeWithReason:", v20);
  objc_release(v19);
  objc_release(v7);
  objc_release(v6);
}
