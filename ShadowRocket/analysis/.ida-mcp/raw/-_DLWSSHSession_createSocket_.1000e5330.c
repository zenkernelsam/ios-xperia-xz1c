// -[DLWSSHSession createSocket] @ 0x1000e5330 size=0x27c
bool __cdecl -[DLWSSHSession createSocket](DLWSSHSession *self, SEL a2)
{
  id v3; // x20
  void *v4; // x21
  id v5; // x20
  unsigned __int8 *v6; // x21
  int v7; // w0
  int v9; // w0
  int v10; // w20
  int v11; // w0
  bool v12; // w21
  DLWLogger *v13; // x20
  NSString *v14; // x19
  int *v15; // x0
  DLWLogger *v16; // x21
  NSString *v17; // x19
  DLWLogger *v19; // x22
  NSString *v20; // x19
  int v21; // [xsp+18h] [xbp-28h] BYREF
  int v22; // [xsp+1Ch] [xbp-24h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession address](self, "address"));
  v4 = objc_msgSend(v3, "length");
  objc_release(v3);
  if ( (unsigned __int64)v4 < 0x10 )
    return 0;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession address](self, "address"));
  v6 = (unsigned __int8 *)objc_msgSend(objc_retainAutorelease(v5), "bytes");
  objc_release(v5);
  v7 = v6[1];
  if ( v7 != 30 && v7 != 2 )
    return 0;
  v9 = socket(v7, 1, 0);
  if ( v9 == -1 )
  {
    if ( byte_100804E10 == 1 )
    {
      v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v14 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      v15 = __error();
      -[DLWLogger log:format:](
        v13,
        "log:format:",
        0,
        CFSTR("ssh session <%@> error create socket %s"),
        v14,
        strerror(*v15));
      objc_release(v14);
      objc_release(v13);
    }
    return 0;
  }
  v10 = v9;
  v22 = 1;
  if ( setsockopt(v9, 0xFFFF, 4, &v22, 4u) == -1 )
  {
    if ( byte_100804E10 == 1 )
    {
      v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v17 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v16,
        "log:format:",
        0,
        CFSTR("ssh session <%@> error enabling address reuse (setsockopt)"),
        v17);
      objc_release(v17);
      objc_release(v16);
    }
    close(v10);
    return 0;
  }
  v21 = 1;
  v11 = setsockopt(v10, 0xFFFF, 4130, &v21, 4u);
  v12 = v11 != -1;
  if ( v11 == -1 )
  {
    if ( byte_100804E10 == 1 )
    {
      v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v20 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v19,
        "log:format:",
        0,
        CFSTR("ssh session <%@> error disabling sigpipe (setsockopt)"),
        v20);
      objc_release(v20);
      objc_release(v19);
    }
    close(v10);
  }
  else
  {
    self->socketFD = v10;
    self->flags |= 0x20u;
  }
  return v12;
}