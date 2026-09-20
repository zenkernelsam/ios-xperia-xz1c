// -[DLWDohSocket maybeCloseWithReason:] @ 0x1001a6568 size=0x1dc
void __cdecl -[DLWDohSocket maybeCloseWithReason:](DLWDohSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  DLWDNSServer *v6; // x22
  NSString *v7; // x23
  DLWChainSocket *v8; // x0
  int flags; // w21
  DLWBackend *v10; // x21
  DLWBackend *v11; // x21
  DLWChainSocket *v12; // x21
  DLWChainSocket *v13; // x21
  nghttp2_session *session; // x0
  DLWDoqSocket *v15; // x21

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer address](v6, "address"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("dns over https <%@> maybe close reason => %@"), v7, v4);
    objc_release(v7);
    objc_release(v6);
    objc_release(v5);
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
  if ( !v8 || (flags = self->flags, objc_release(v8), (flags & 0x200) != 0) )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
    objc_release(v10);
    if ( v10 )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
      -[DLWBackend setDelegate:](v11, "setDelegate:", 0);
      objc_release(v11);
      -[DLWDobSocket setBackend:](self, "setBackend:", 0);
    }
    v12 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
    objc_release(v12);
    if ( v12 )
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
      -[DLWChainSocket setDelegate:](v13, "setDelegate:", 0);
      objc_release(v13);
      -[DLWDobSocket setSocket:](self, "setSocket:", 0);
    }
    session = self->session;
    if ( session )
    {
      nghttp2_session_del((__int64)session);
      self->session = 0;
    }
    if ( (self->flags & 0x188) != 0x88
      || (v15 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket quic](self, "quic")), objc_release(v15), !v15) )
    {
      -[DLWDohSocket closeWithReason:](self, "closeWithReason:", v4);
    }
  }
  objc_release(v4);
}