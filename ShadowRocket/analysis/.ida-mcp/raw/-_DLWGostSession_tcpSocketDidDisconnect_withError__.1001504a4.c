// -[DLWGostSession tcpSocketDidDisconnect:withError:] @ 0x1001504a4 size=0x25c
void __cdecl -[DLWGostSession tcpSocketDidDisconnect:withError:](DLWGostSession *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x21
  DLWLogger *v8; // x22
  NSString *v9; // x23
  DLWServer *v10; // x24
  id v11; // x25
  void *v12; // x26
  const __CFString *v13; // x0
  __CFString *v14; // x27
  const __CFString *v15; // x8
  DLWChainSocket *v16; // x22
  DLWChainSocket *v17; // x22
  DLWChainSocket *v18; // x22
  DLWMuxSessionDelegate *v19; // x22

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( v7 )
  {
    if ( !byte_100804E10 )
      goto LABEL_9;
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWServer localizedDescription](v10, "localizedDescription"));
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "localizedDescription"));
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "localizedFailureReason"));
    v14 = (__CFString *)v13;
    v15 = CFSTR("none");
    if ( v13 )
      v15 = v13;
    -[DLWLogger log:format:](
      v8,
      "log:format:",
      3,
      CFSTR("gost session <%@> disconnect %@ error => %@ reason => %@"),
      v9,
      v11,
      v12,
      v15);
    objc_release(v14);
    objc_release(v12);
  }
  else
  {
    if ( !byte_100804E10 )
      goto LABEL_9;
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWServer localizedDescription](v10, "localizedDescription"));
    -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("gost session <%@> disconnect %@"), v9, v11);
  }
  objc_release(v11);
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
LABEL_9:
  v16 = objc_retainAutoreleasedReturnValue(-[DLWGostSession socket](self, "socket"));
  objc_release(v16);
  if ( v16 )
  {
    v17 = objc_retainAutoreleasedReturnValue(-[DLWGostSession socket](self, "socket"));
    -[DLWChainSocket setDelegate:](v17, "setDelegate:", 0);
    objc_release(v17);
    v18 = objc_retainAutoreleasedReturnValue(-[DLWGostSession socket](self, "socket"));
    -[DLWChainSocket removeSocket:](v18, "removeSocket:", v6);
    objc_release(v18);
    -[DLWGostSession setSocket:](self, "setSocket:", 0);
  }
  v19 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  -[DLWMuxSessionDelegate muxSessionDidDisconnect:withError:](v19, "muxSessionDidDisconnect:withError:", self, v7);
  objc_release(v19);
  objc_release(v7);
  objc_release(v6);
}