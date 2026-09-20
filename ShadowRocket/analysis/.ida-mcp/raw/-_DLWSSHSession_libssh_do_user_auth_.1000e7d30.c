// -[DLWSSHSession libssh_do_user_auth] @ 0x1000e7d30 size=0x3a8
void __cdecl -[DLWSSHSession libssh_do_user_auth](DLWSSHSession *self, SEL a2)
{
  DLWServer *v3; // x21
  NSString *v4; // x19
  DLWServer *v5; // x21
  __CFString *v6; // x0
  __CFString *v7; // x22
  void *v8; // x23
  int v9; // w21
  const __CFString *v10; // x22
  DLWServer *v11; // x21
  __CFString *v12; // x0
  __CFString *v13; // x22
  void *v14; // x23
  DLWServer *v15; // x21
  __CFString *v16; // x0
  __CFString *v17; // x22
  void *v18; // x24
  __int64 v19; // x3
  __int64 v20; // x4
  __int64 v21; // x5
  __int64 v22; // x6
  __int64 v23; // x7
  DLWLogger *v24; // x23
  NSString *v25; // x24
  DLWLogger *v26; // x21
  NSString *v27; // x22
  DLWLogger *v28; // x21
  NSString *v29; // x20
  __int64 v30; // [xsp+0h] [xbp-50h]
  unsigned __int8 *v31; // [xsp+8h] [xbp-48h]

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer path](v3, "path"));
  objc_release(v3);
  if ( !-[NSString length](v4, "length") )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWServer user](v11, "user"));
    v13 = v12;
    if ( !v12 )
      v12 = &stru_100735290;
    v14 = -[__CFString UTF8String](objc_retainAutorelease(v12), "UTF8String");
    objc_release(v13);
    objc_release(v11);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v16 = objc_retainAutoreleasedReturnValue(-[DLWServer password](v15, "password"));
    v17 = v16;
    if ( !v16 )
      v16 = &stru_100735290;
    v18 = -[__CFString UTF8String](objc_retainAutorelease(v16), "UTF8String");
    objc_release(v17);
    objc_release(v15);
    v9 = ssh_userauth_password((__int64)self->session, (__int64)v14, (__int64)v18, v19, v20, v21, v22, v23, v30, v31);
    if ( byte_100804E10 != 1 )
      goto LABEL_14;
    v10 = CFSTR("ssh session <%@> userauth password");
    goto LABEL_13;
  }
  if ( self->authIdentity )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWServer user](v5, "user"));
    v7 = v6;
    if ( !v6 )
      v6 = &stru_100735290;
    v8 = -[__CFString UTF8String](objc_retainAutorelease(v6), "UTF8String");
    objc_release(v7);
    objc_release(v5);
    v9 = ssh_userauth_identity((__int64)self->session, (__int64)v8, (__int64)self->authIdentity);
    if ( (byte_100804E10 & 1) == 0 )
      goto LABEL_14;
    v10 = CFSTR("ssh session <%@> userauth private key");
LABEL_13:
    v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v25 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v24, "log:format:", 3, v10, v25);
    objc_release(v25);
    objc_release(v24);
LABEL_14:
    if ( v9 == -2 )
    {
      if ( byte_100804E10 == 1 )
      {
        v26 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v27 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](v26, "log:format:", 3, CFSTR("ssh session <%@> userauth would block"), v27);
        objc_release(v27);
        objc_release(v26);
      }
      -[DLWSSHSession resumeReadSource](self, "resumeReadSource");
      if ( (unsigned int)ssh_session_wants_write(self->session) )
        -[DLWSSHSession resumeWriteSource](self, "resumeWriteSource");
      goto LABEL_28;
    }
    if ( (v9 & 0x80000000) == 0 )
    {
      -[DLWSSHSession libssh_done_user_auth](self, "libssh_done_user_auth");
      goto LABEL_28;
    }
    v28 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("userauth error => %s"),
              ssh_session_last_error(self->session)));
    -[DLWSSHSession closeWithReason:](self, "closeWithReason:", v28);
LABEL_26:
    objc_release(v28);
    goto LABEL_28;
  }
  if ( (self->flags & 0x200) == 0 && !-[DLWSSHSession libssh_prepare_identity](self, "libssh_prepare_identity") )
  {
    -[DLWSSHSession closeWithReason:](self, "closeWithReason:", CFSTR("identity file invalid"));
    goto LABEL_28;
  }
  if ( byte_100804E10 == 1 )
  {
    v28 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v29 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v28, "log:format:", 3, CFSTR("ssh session <%@> waiting for private key identity"), v29);
    objc_release(v29);
    goto LABEL_26;
  }
LABEL_28:
  objc_release(v4);
}