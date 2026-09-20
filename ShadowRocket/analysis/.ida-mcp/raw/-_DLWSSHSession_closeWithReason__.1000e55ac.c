// -[DLWSSHSession closeWithReason:] @ 0x1000e55ac size=0x2d8
void __cdecl -[DLWSSHSession closeWithReason:](DLWSSHSession *self, SEL a2, id a3)
{
  __CFString *v4; // x19
  DLWLogger *v5; // x21
  NSString *v6; // x0
  NSString *v7; // x22
  const __CFString *v8; // x8
  DLWDispatchTimer *v9; // x21
  ssh_auth_identity_st *authIdentity; // x0
  DLWDispatchTimer *v11; // x21
  ssh_session_st *session; // x21
  DLWMuxSessionDelegate *v13; // x21
  DLWSSHSession *v14; // x0
  const __CFString *v15; // x23
  DLWSSHSession *v16; // x22
  NSDictionary *v17; // x23
  NSError *v18; // x20
  NSErrorUserInfoKey v19; // [xsp+18h] [xbp-48h] BYREF
  const __CFString *v20; // [xsp+20h] [xbp-40h] BYREF

  v4 = (__CFString *)objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    v7 = v6;
    v8 = CFSTR("dealloc");
    if ( v4 )
      v8 = v4;
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("ssh session <%@> close reason => %@"), v6, v8);
    objc_release(v7);
    objc_release(v5);
  }
  if ( (self->flags & 4) == 0 )
  {
    ++self->stateIndex;
    self->flags = self->flags & 0xFFFFFF9B | 4;
    -[DLWMuxSession setConnected:](self, "setConnected:", 0);
    -[DLWSSHSession setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
    -[DLWSSHSession setIdentityFile:](self, "setIdentityFile:", 0);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWSSHSession connectTimer](self, "connectTimer"));
    -[DLWDispatchTimer stop](v9, "stop");
    objc_release(v9);
    -[DLWSSHSession setConnectTimer:](self, "setConnectTimer:", 0);
    authIdentity = self->authIdentity;
    if ( authIdentity )
    {
      ssh_auth_identity_free(authIdentity);
      self->authIdentity = 0;
    }
    v11 = objc_retainAutoreleasedReturnValue(-[DLWSSHSession heartbeatTimer](self, "heartbeatTimer"));
    -[DLWDispatchTimer stop](v11, "stop");
    objc_release(v11);
    -[DLWSSHSession setHeartbeatTimer:](self, "setHeartbeatTimer:", 0);
    session = self->session;
    if ( session )
    {
      ssh_session_disconnect((int)session, (char *)-[__CFString UTF8String](objc_retainAutorelease(v4), "UTF8String"));
      ssh_session_free(self->session);
      self->session = 0;
    }
    -[DLWSSHSession unsetReadWriteEvent](self, "unsetReadWriteEvent");
    if ( (self->flags & 0x10) != 0 )
    {
      -[DLWMuxSession setDelegate:](self, "setDelegate:", 0);
    }
    else
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
      if ( v13 )
      {
        if ( v4 )
          v14 = self;
        else
          v14 = 0;
        if ( v4 )
          v15 = v4;
        else
          v15 = CFSTR("dealloc");
        v16 = objc_retain(v14);
        -[DLWMuxSession setDelegate:](self, "setDelegate:", 0);
        v19 = NSLocalizedDescriptionKey;
        v20 = v15;
        v17 = objc_retainAutoreleasedReturnValue(
                +[NSDictionary dictionaryWithObjects:forKeys:count:](
                  &OBJC_CLASS___NSDictionary,
                  "dictionaryWithObjects:forKeys:count:",
                  &v20,
                  &v19,
                  1));
        v18 = objc_retainAutoreleasedReturnValue(
                +[NSError errorWithDomain:code:userInfo:](
                  &OBJC_CLASS___NSError,
                  "errorWithDomain:code:userInfo:",
                  CFSTR("DLWSSHSession"),
                  -1,
                  v17));
        objc_release(v17);
        -[DLWMuxSessionDelegate muxSessionDidDisconnect:withError:](v13, "muxSessionDidDisconnect:withError:", v16, v18);
        objc_release(v16);
        objc_release(v18);
      }
      objc_release(v13);
    }
  }
  objc_release(v4);
}