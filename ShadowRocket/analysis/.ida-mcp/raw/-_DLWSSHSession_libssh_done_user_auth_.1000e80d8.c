// -[DLWSSHSession libssh_done_user_auth] @ 0x1000e80d8 size=0x148
void __cdecl -[DLWSSHSession libssh_done_user_auth](DLWSSHSession *self, SEL a2)
{
  DLWLogger *v3; // x20
  NSString *v4; // x21
  ssh_auth_identity_st *authIdentity; // x0
  DLWMuxSessionDelegate *v6; // x20

  if ( !-[DLWMuxSession handshaked](self, "handshaked") )
  {
    if ( byte_100804E10 == 1 )
    {
      v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("ssh session <%@> userauth success"), v4);
      objc_release(v4);
      objc_release(v3);
    }
    -[DLWMuxSession setHandshaked:](self, "setHandshaked:", 1);
    self->flags |= 0x500u;
    authIdentity = self->authIdentity;
    if ( authIdentity )
    {
      ssh_auth_identity_free(authIdentity);
      self->authIdentity = 0;
    }
    -[DLWSSHSession setIdentityFile:](self, "setIdentityFile:", 0);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
    -[DLWMuxSessionDelegate muxSessionDidHandshake:](v6, "muxSessionDidHandshake:", self);
    objc_release(v6);
    -[DLWSSHSession startHeartbeatTimer](self, "startHeartbeatTimer");
    -[DLWSSHSession libssh_do_read](self, "libssh_do_read");
    if ( self->session )
    {
      if ( (self->flags & 4) == 0 )
        -[DLWSSHSession maybeDequeueWrite](self, "maybeDequeueWrite");
    }
  }
}