// -[DLWProxyStream socket:didWriteDataWithTag:] @ 0x1001968fc
void __cdecl -[DLWProxyStream socket:didWriteDataWithTag:](DLWProxyStream *self, SEL a2, id a3, signed __int64 a4)
{
  id v6; // x19
  char *v7; // x2
  DLWHTTP2MitmSession *v8; // x21
  DLWHTTP2MitmSession *v9; // x20
  DLWProxyStream *v10; // x20
  DLWRuleManager *v11; // x21
  NSString *v12; // x22
  OS_dispatch_queue *v13; // x23
  _QWORD v14[4]; // [xsp+8h] [xbp-58h] BYREF
  id v15; // [xsp+28h] [xbp-38h]

  v6 = objc_retain(a3);
  if ( a4 == -18 )
  {
LABEL_2:
    -[DLWProxyStream close](self, "close");
    goto LABEL_22;
  }
  if ( a4 >= 1 )
  {
    if ( -[DLWProxyStream pendingLocalWrite](self, "pendingLocalWrite") >= a4 )
      v7 = (char *)-[DLWProxyStream pendingLocalWrite](self, "pendingLocalWrite") - a4;
    else
      v7 = 0;
    -[DLWProxyStream setPendingLocalWrite:](self, "setPendingLocalWrite:", v7);
  }
  if ( (-[DLWBaseStream flags](self, "flags") & 1) != 0 )
  {
    if ( -[DLWProxyStream pendingLocalWrite](self, "pendingLocalWrite") )
      goto LABEL_22;
    goto LABEL_2;
  }
  if ( -[DLWProxyStream remoteReadBackpressured](self, "remoteReadBackpressured")
    && -[DLWProxyStream pendingLocalWrite](self, "pendingLocalWrite") <= 0x10000 )
  {
    -[DLWProxyStream setRemoteReadBackpressured:](self, "setRemoteReadBackpressured:", 0);
    -[DLWProxyStream readRemoteData](self, "readRemoteData");
  }
  if ( a4 == -8 )
  {
    v10 = objc_retain(self);
    v11 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](v10, "host"));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](v10, "queue"));
    v14[0] = _NSConcreteStackBlock;
    v14[1] = 3254779904LL;
    v14[2] = sub_100196B08;
    v14[3] = &unk_10071D170;
    v15 = v10;
    v9 = objc_retain(v10);
    -[DLWRuleManager lookupCertsWithHost:queue:callback:](v11, "lookupCertsWithHost:queue:callback:", v12, v13, v14);
    objc_release(v13);
    objc_release(v12);
    objc_release(v11);
    objc_release(v15);
    goto LABEL_21;
  }
  if ( a4 == -15 )
  {
    if ( -[DLWProxyStream pendingHTTP2ClientWriteCount](self, "pendingHTTP2ClientWriteCount") )
      -[DLWProxyStream setPendingHTTP2ClientWriteCount:](
        self,
        "setPendingHTTP2ClientWriteCount:",
        (char *)-[DLWProxyStream pendingHTTP2ClientWriteCount](self, "pendingHTTP2ClientWriteCount") - 1);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream http2Session](self, "http2Session"));
    objc_release(v8);
    if ( v8 )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream http2Session](self, "http2Session"));
      -[DLWHTTP2MitmSession resumeSendingDataToClient](v9, "resumeSendingDataToClient");
LABEL_21:
      objc_release(v9);
    }
  }
LABEL_22:
  objc_release(v6);
}
