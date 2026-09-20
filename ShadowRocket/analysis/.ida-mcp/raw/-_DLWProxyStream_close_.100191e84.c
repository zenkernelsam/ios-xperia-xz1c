// -[DLWProxyStream close] @ 0x100191e84
void __cdecl -[DLWProxyStream close](DLWProxyStream *self, SEL a2)
{
  DLWScriptMessage *v3; // x0
  unsigned int v4; // w21
  unsigned int v5; // w0
  unsigned int v6; // w20
  unsigned int v7; // w0
  DLWLogger *v8; // x20
  NSNumber *v9; // x21
  NSString *v10; // x19
  GCDAsyncSocket *v11; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingMessage](self, "pendingMessage"));
  if ( v3 )
  {
    objc_release(v3);
  }
  else if ( (-[DLWBaseStream flags](self, "flags") & 0x100000) == 0 )
  {
    goto LABEL_5;
  }
  -[DLWScriptStream cancelPendingScriptEvaluation](self, "cancelPendingScriptEvaluation");
LABEL_5:
  v4 = -[DLWBaseStream flags](self, "flags");
  v5 = -[DLWBaseStream flags](self, "flags");
  v6 = v5;
  if ( (v4 & 0x100000) != 0 )
  {
    -[DLWBaseStream setFlags:](self, "setFlags:", v5 | 1);
    if ( byte_100804E10 == 1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
      -[DLWLogger log:format:](
        v8,
        "log:format:",
        3,
        CFSTR("proxy stream <%@> client close after writes => %@"),
        v9,
        v10);
      objc_release(v10);
      objc_release(v9);
      objc_release(v8);
    }
  }
  else
  {
    v7 = -[DLWBaseStream flags](self, "flags");
    if ( (v6 & 0x80000) != 0 )
    {
      -[DLWBaseStream setFlags:](self, "setFlags:", v7 | 0x80);
      v11 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
      -[DLWProxyStream cleanupPreservingLocal:](self, "cleanupPreservingLocal:", v11 != 0);
      objc_release(v11);
    }
    else
    {
      if ( (v7 & 0x80) == 0 )
        -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x80);
      -[DLWProxyStream cleanupPreservingLocal:](self, "cleanupPreservingLocal:", 0);
    }
    -[DLWProxyStream dequeueStream](self, "dequeueStream");
  }
}
