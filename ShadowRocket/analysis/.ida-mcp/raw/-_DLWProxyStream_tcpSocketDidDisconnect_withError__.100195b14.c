// -[DLWProxyStream tcpSocketDidDisconnect:withError:] @ 0x100195b14
void __cdecl -[DLWProxyStream tcpSocketDidDisconnect:withError:](DLWProxyStream *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x21
  DLWLogger *v8; // x22
  NSNumber *v9; // x23
  NSString *v10; // x24
  const __CFString *v11; // x25
  const __CFString *v12; // x28
  NSString *v13; // x0
  void *v14; // x26
  const __CFString *v15; // x0
  __CFString *v16; // x27
  __int64 v17; // d0
  NSString *v18; // x25
  __int64 v19; // d0
  NSString *v20; // [xsp+28h] [xbp-58h]

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( !v7 )
  {
    if ( !byte_100804E10 )
      goto LABEL_17;
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
    v18 = v10;
    if ( !v10 )
      v18 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
    -[DLWScriptStream activeTime](self, "activeTime");
    -[DLWLogger log:format:](
      v8,
      "log:format:",
      3,
      CFSTR("proxy stream <%@> socket did disconnect => %@ cost => %f ms"),
      v9,
      v18,
      v19);
    if ( v10 )
      goto LABEL_11;
LABEL_10:
    objc_release(v18);
LABEL_11:
    objc_release(v10);
    objc_release(v9);
    objc_release(v8);
    goto LABEL_17;
  }
  if ( byte_100804E10 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
    v11 = CFSTR("none");
    v12 = (const __CFString *)v10;
    if ( !v10 )
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
      v20 = v13;
      if ( v13 )
        v12 = (const __CFString *)v13;
      else
        v12 = CFSTR("none");
    }
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "localizedDescription"));
    v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "localizedFailureReason"));
    v16 = (__CFString *)v15;
    if ( v15 )
      v11 = v15;
    -[DLWScriptStream activeTime](self, "activeTime");
    -[DLWLogger log:format:](
      v8,
      "log:format:",
      3,
      CFSTR("proxy stream <%@> disconnect %@ error => %@ reason => %@ cost => %f ms"),
      v9,
      v12,
      v14,
      v11,
      v17);
    objc_release(v16);
    objc_release(v14);
    v18 = v20;
    if ( v10 )
      goto LABEL_11;
    goto LABEL_10;
  }
LABEL_17:
  -[DLWScriptStream closeRemoteSocket:withError:](self, "closeRemoteSocket:withError:", v6, v7);
  objc_release(v7);
  objc_release(v6);
}
