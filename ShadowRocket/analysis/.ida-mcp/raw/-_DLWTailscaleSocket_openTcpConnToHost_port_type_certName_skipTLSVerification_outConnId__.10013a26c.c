// -[DLWTailscaleSocket openTcpConnToHost:port:type:certName:skipTLSVerification:outConnId:] @ 0x10013a26c
// local variable allocation has failed, the output may be wrong!
int __cdecl -[DLWTailscaleSocket openTcpConnToHost:port:type:certName:skipTLSVerification:outConnId:](
        DLWTailscaleSocket *self,
        SEL a2,
        const char *a3,
        unsigned __int16 a4,
        int a5,
        const char *a6,
        bool a7,
        int *a8)
{
  int v8; // w27
  __int64 v12; // x24
  __int64 v13; // x25
  __int64 nextConnId; // x21
  NSString *v16; // x20
  DLWTailscaleTCPConnection *v17; // x27
  OS_dispatch_queue *v18; // x28
  DLWTailscaleTCPConnection *v19; // x24
  NSMutableDictionary *v20; // x23
  NSNumber *v21; // x25
  __int64 v23; // [xsp+0h] [xbp-60h]

  v8 = -1;
  if ( a3 && a8 )
  {
    v12 = *(_QWORD *)&a5;
    v13 = a4;
    nextConnId = (unsigned int)self->_nextConnId;
    self->_nextConnId = nextConnId + 1;
    v16 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:"));
    if ( a6 )
      a6 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", a6));
    v17 = objc_alloc(&OBJC_CLASS___DLWTailscaleTCPConnection);
    v18 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
    LOBYTE(v23) = a7;
    v19 = -[DLWTailscaleTCPConnection initWithConnId:host:port:type:certName:useTLS:skipTLSVerification:queue:](
            v17,
            "initWithConnId:host:port:type:certName:useTLS:skipTLSVerification:queue:",
            nextConnId,
            v16,
            v13,
            v12,
            a6,
            1,
            v23,
            v18);
    objc_release(v18);
    if ( v19 )
    {
      -[DLWTailscaleTCPConnection setDelegate:](v19, "setDelegate:", self);
      v20 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tcpConnections](self, "tcpConnections"));
      v21 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", nextConnId));
      -[NSMutableDictionary setObject:forKeyedSubscript:](v20, "setObject:forKeyedSubscript:", v19, v21);
      objc_release(v21);
      objc_release(v20);
      -[DLWTailscaleTCPConnection start](v19, "start");
      v8 = 0;
      *a8 = nextConnId;
    }
    else
    {
      v8 = -1;
    }
    objc_release(v19);
    objc_release((id)a6);
    objc_release(v16);
  }
  return v8;
}
