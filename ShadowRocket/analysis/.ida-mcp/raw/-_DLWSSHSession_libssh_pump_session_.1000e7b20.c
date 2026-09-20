// -[DLWSSHSession libssh_pump_session] @ 0x1000e7b20 size=0x210
void __cdecl -[DLWSSHSession libssh_pump_session](DLWSSHSession *self, SEL a2)
{
  unsigned int flags; // w8
  int v4; // w0
  DLWLogger *v5; // x22
  NSString *v6; // x23
  DLWLogger *v7; // x22
  NSString *v8; // x23
  NSString *v9; // x20
  __int128 v10; // [xsp+30h] [xbp-90h] BYREF
  __int128 v11; // [xsp+40h] [xbp-80h]
  __int128 v12; // [xsp+50h] [xbp-70h]
  __int128 v13; // [xsp+60h] [xbp-60h]

  if ( self->session )
  {
    flags = self->flags;
    while ( (flags & 4) == 0 )
    {
      if ( (flags & 0x100) != 0 )
      {
        -[DLWSSHSession libssh_do_read](self, "libssh_do_read");
        return;
      }
      if ( (flags & 0x80) != 0 )
      {
        -[DLWSSHSession libssh_do_user_auth](self, "libssh_do_user_auth");
        return;
      }
      v4 = ssh_session_handshake();
      if ( v4 == -2 )
      {
        -[DLWSSHSession resumeReadSource](self, "resumeReadSource");
        if ( (unsigned int)ssh_session_wants_write(self->session) )
          -[DLWSSHSession resumeWriteSource](self, "resumeWriteSource");
        return;
      }
      if ( v4 < 0 )
      {
        v9 = objc_retainAutoreleasedReturnValue(
               +[NSString stringWithFormat:](
                 &OBJC_CLASS___NSString,
                 "stringWithFormat:",
                 CFSTR("handshake %s"),
                 ssh_session_last_error(self->session)));
        -[DLWSSHSession closeWithReason:](self, "closeWithReason:", v9);
        objc_release(v9);
        return;
      }
      if ( byte_100804E10 == 1 )
      {
        v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("ssh session <%@> handshake success"), v6);
        objc_release(v6);
        objc_release(v5);
        if ( (byte_100804E10 & 1) != 0 )
        {
          v12 = 0u;
          v13 = 0u;
          v10 = 0u;
          v11 = 0u;
          if ( !(unsigned int)ssh_session_get_algorithms(self->session, &v10) && byte_100804E10 == 1 )
          {
            v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
            -[DLWLogger log:format:](
              v7,
              "log:format:",
              3,
              CFSTR("ssh session <%@> algorithm => kex:%s hostkey:%s cipher_c2s:%s cipher_s2c:%s"),
              v8,
              v10,
              v11);
            objc_release(v8);
            objc_release(v7);
          }
        }
      }
      flags = self->flags | 0x80;
      self->flags = flags;
      if ( !self->session )
        return;
    }
  }
}