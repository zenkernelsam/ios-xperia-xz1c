// -[DLWAnyTLSSession tcpSocketDidDisconnect:withError:] @ 0x10004b4bc size=0x1b0
void __cdecl -[DLWAnyTLSSession tcpSocketDidDisconnect:withError:](DLWAnyTLSSession *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  DLWLogger *v8; // x22
  NSString *v9; // x23
  const __CFString *v10; // x0
  __CFString *v11; // x24
  const __CFString *v12; // x8
  DLWChainSocket *v13; // x22
  DLWChainSocket *v14; // x22
  DLWChainSocket *v15; // x22
  _BOOL4 sessionCloseRequested; // w23
  DLWMuxSessionDelegate *v17; // x0
  DLWMuxSessionDelegate *v18; // x22

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "localizedDescription"));
    v11 = (__CFString *)v10;
    v12 = CFSTR("none");
    if ( v10 )
      v12 = v10;
    -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("anytls session <%@> disconnect => %@"), v9, v12);
    objc_release(v11);
    objc_release(v9);
    objc_release(v8);
  }
  v13 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSSession remote](self, "remote"));
  objc_release(v13);
  if ( v13 )
  {
    v14 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSSession remote](self, "remote"));
    -[DLWChainSocket setDelegate:](v14, "setDelegate:", 0);
    objc_release(v14);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSSession remote](self, "remote"));
    -[DLWChainSocket removeSocket:](v15, "removeSocket:", v6);
    objc_release(v15);
    -[DLWAnyTLSSession setRemote:](self, "setRemote:", 0);
  }
  -[DLWMuxSession setCloseWait:](self, "setCloseWait:", 0);
  sessionCloseRequested = self->sessionCloseRequested;
  v17 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  v18 = v17;
  if ( sessionCloseRequested )
    -[DLWMuxSessionDelegate muxSessionDidCloseWait:](v17, "muxSessionDidCloseWait:", self);
  else
    -[DLWMuxSessionDelegate muxSessionDidDisconnect:withError:](v17, "muxSessionDidDisconnect:withError:", self, v7);
  objc_release(v18);
  objc_release(v7);
  objc_release(v6);
}