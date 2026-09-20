// -[DLWKcpSession createSocket] @ 0x10016cebc size=0x404
bool __cdecl -[DLWKcpSession createSocket](DLWKcpSession *self, SEL a2)
{
  id v3; // x19
  const sockaddr *v4; // x22
  int v5; // w0
  int v6; // w20
  int v7; // w1
  int v8; // w2
  bool v9; // w20
  DLWLogger *v10; // x22
  NSString *v11; // x21
  int *v12; // x0
  DLWLogger *v13; // x22
  NSString *v14; // x21
  DLWLogger *v15; // x22
  NSString *v16; // x21
  DLWLogger *v17; // x22
  NSString *v18; // x21
  int *v19; // x0
  DLWLogger *v20; // x22
  NSString *v21; // x21
  unsigned int v23; // [xsp+14h] [xbp-2Ch] BYREF
  int v24; // [xsp+18h] [xbp-28h] BYREF
  int v25; // [xsp+1Ch] [xbp-24h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession nextAddress](self, "nextAddress"));
  v4 = (const sockaddr *)objc_msgSend(objc_retainAutorelease(v3), "bytes");
  v5 = socket(v4->sa_family, 2, 0);
  v6 = v5;
  if ( v5 == -1 )
  {
    if ( byte_100804E10 == 1 )
    {
      v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      v12 = __error();
      -[DLWLogger log:format:](
        v10,
        "log:format:",
        3,
        CFSTR("kcp session <%@> error create socket (%s)"),
        v11,
        strerror(*v12));
      objc_release(v11);
      objc_release(v10);
    }
    goto LABEL_32;
  }
  if ( fcntl(v5, 4, 4) == -1 )
  {
    if ( byte_100804E10 == 1 )
    {
      v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v14 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v13,
        "log:format:",
        0,
        CFSTR("kcp session <%@> error enabling non-blocking IO on socket (fcntl)"),
        v14);
      objc_release(v14);
      objc_release(v13);
    }
    close(v6);
    goto LABEL_32;
  }
  v25 = 1;
  if ( setsockopt(v6, 0xFFFF, 4, &v25, 4u) == -1 )
  {
    if ( byte_100804E10 == 1 )
    {
      v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v16 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v15,
        "log:format:",
        0,
        CFSTR("kcp session <%@> error enabling address reuse (setsockopt)"),
        v16);
      objc_release(v16);
      objc_release(v15);
    }
    close(v6);
    goto LABEL_32;
  }
  v24 = 1;
  if ( setsockopt(v6, 0xFFFF, 4130, &v24, 4u) == -1 )
  {
    if ( byte_100804E10 == 1 )
    {
      v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v18 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v17,
        "log:format:",
        0,
        CFSTR("kcp session <%@> error disabling sigpipe (setsockopt)"),
        v18);
LABEL_27:
      objc_release(v18);
      objc_release(v17);
    }
LABEL_31:
    close(v6);
LABEL_32:
    v9 = 0;
    goto LABEL_33;
  }
  if ( -[DLWKcpSession dscp](self, "dscp") >= 1 )
  {
    v23 = -[DLWKcpSession dscp](self, "dscp");
    v7 = v4->sa_family == 2 ? 0 : 41;
    v8 = v4->sa_family == 2 ? 3 : 36;
    if ( setsockopt(v6, v7, v8, &v23, 4u) == -1 )
    {
      if ( byte_100804E10 == 1 )
      {
        v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v21 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](v20, "log:format:", 0, CFSTR("kcp session <%@> error set ip tos (setsockopt)"), v21);
        objc_release(v21);
        objc_release(v20);
      }
      goto LABEL_31;
    }
  }
  if ( connect(v6, v4, v4->sa_len) < 0 )
  {
    if ( byte_100804E10 == 1 )
    {
      v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v18 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      v19 = __error();
      -[DLWLogger log:format:](v17, "log:format:", 0, CFSTR("kcp session <%@> connect error %s"), v18, strerror(*v19));
      goto LABEL_27;
    }
    goto LABEL_31;
  }
  self->socketFD = v6;
  v9 = 1;
LABEL_33:
  objc_release(v3);
  return v9;
}