// -[DLWDohSocket tcpSocket:didReadData:withTag:] @ 0x1001a88e8 size=0x1ac
void __cdecl -[DLWDohSocket tcpSocket:didReadData:withTag:](
        DLWDohSocket *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  id v7; // x19
  id v8; // x20
  DLWDNSServer *v9; // x22
  unsigned int v10; // w23
  id v11; // x22
  NSString *v12; // x22
  nghttp2_session *session; // x22

  v7 = objc_retain(a3);
  v8 = objc_retain(a4);
  if ( (self->flags & 0x20) == 0 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v10 = -[DLWDNSServer isInProxyPass](v9, "isInProxyPass");
    objc_release(v9);
    if ( v10 )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backendReadData:socket:](self, "backendReadData:socket:", v8, v7));
      objc_release(v8);
      v8 = v11;
    }
    if ( objc_msgSend(v8, "length") )
    {
      if ( (self->flags & 4) != 0 )
      {
        session = self->session;
        if ( session )
          nghttp2_session_mem_recv(
            (__int64)session,
            (__int64)objc_msgSend(objc_retainAutorelease(v8), "bytes"),
            (__int64)objc_msgSend(v8, "length"));
      }
      else if ( (unsigned int)llhttp_execute(
                                &self->parser,
                                objc_msgSend(objc_retainAutorelease(v8), "bytes"),
                                objc_msgSend(v8, "length")) )
      {
        -[DLWDohSocket setUpgraded:](self, "setUpgraded:", 5);
        v12 = objc_retainAutoreleasedReturnValue(
                +[NSString stringWithFormat:](
                  &OBJC_CLASS___NSString,
                  "stringWithFormat:",
                  CFSTR("response error => %s"),
                  llhttp_get_error_reason(&self->parser)));
        -[DLWDohSocket closeWithReason:](self, "closeWithReason:", v12);
        objc_release(v12);
        goto LABEL_11;
      }
    }
    self->flags |= 0x40u;
    objc_msgSend(v7, "readDataWithTimeout:tag:", 1, -1.0);
  }
LABEL_11:
  objc_release(v8);
  objc_release(v7);
}