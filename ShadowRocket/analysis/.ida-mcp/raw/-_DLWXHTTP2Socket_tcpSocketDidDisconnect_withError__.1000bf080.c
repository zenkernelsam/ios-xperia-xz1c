// -[DLWXHTTP2Socket tcpSocketDidDisconnect:withError:] @ 0x1000bf080
void __cdecl -[DLWXHTTP2Socket tcpSocketDidDisconnect:withError:](DLWXHTTP2Socket *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  DLWLogger *v8; // x22
  NSString *v9; // x23
  DLWChainSocket *v10; // x22
  DLWChainSocket *v11; // x22
  DLWChainSocket *v12; // x22
  DLWXHTTPSession *v13; // x22
  DLWMuxSessionDelegate *v14; // x23
  DLWXHTTPSession *v15; // x21

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v8, "log:format:", 0, CFSTR("xhttp h2 session <%@> disconnect error => %@"), v9, v7);
    objc_release(v9);
    objc_release(v8);
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket socket](self, "socket"));
  objc_release(v10);
  if ( v10 )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket socket](self, "socket"));
    -[DLWChainSocket setDelegate:](v11, "setDelegate:", 0);
    objc_release(v11);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket socket](self, "socket"));
    -[DLWChainSocket removeSocket:](v12, "removeSocket:", v6);
    objc_release(v12);
    -[DLWXHTTP2Socket setSocket:](self, "setSocket:", 0);
  }
  if ( !-[DLWXHTTPSocket closed](self, "closed") )
  {
    v13 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
    v14 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](v13, "delegate"));
    v15 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
    -[DLWMuxSessionDelegate muxSessionDidDisconnect:withError:](v14, "muxSessionDidDisconnect:withError:", v15, v7);
    objc_release(v15);
    objc_release(v14);
    objc_release(v13);
  }
  objc_release(v7);
  objc_release(v6);
}
