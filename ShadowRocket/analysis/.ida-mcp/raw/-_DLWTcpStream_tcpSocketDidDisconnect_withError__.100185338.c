// -[DLWTcpStream tcpSocketDidDisconnect:withError:] @ 0x100185338
void __cdecl -[DLWTcpStream tcpSocketDidDisconnect:withError:](DLWTcpStream *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x21
  DLWLogger *v8; // x22
  NSNumber *v9; // x23
  id v10; // x24
  void *v11; // x25
  const __CFString *v12; // x0
  __CFString *v13; // x26
  const __CFString *v14; // x8

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( v7 )
  {
    if ( byte_100804E10 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream debugDestination](self, "debugDestination"));
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "localizedDescription"));
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "localizedFailureReason"));
      v13 = (__CFString *)v12;
      v14 = CFSTR("none");
      if ( v12 )
        v14 = v12;
      -[DLWLogger log:format:](
        v8,
        "log:format:",
        3,
        CFSTR("tcp stream <%@> did disconnect %@ error => %@ reason => %@"),
        v9,
        v10,
        v11,
        v14);
      objc_release(v13);
      objc_release(v11);
      goto LABEL_8;
    }
  }
  else if ( byte_100804E10 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream debugDestination](self, "debugDestination"));
    -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("tcp stream <%@> did disconnect %@"), v9, v10);
LABEL_8:
    objc_release(v10);
    objc_release(v9);
    objc_release(v8);
  }
  -[DLWScriptStream closeRemoteSocket:withError:](self, "closeRemoteSocket:withError:", v6, v7);
  objc_release(v7);
  objc_release(v6);
}
