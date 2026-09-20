// -[DLWTcpSocket ALPN] @ 0x10015dad8
id __cdecl -[DLWTcpSocket ALPN](DLWTcpSocket *self, SEL a2)
{
  unsigned int v3; // w0
  NSString *v4; // x20
  DLWLwipSocket *v5; // x19
  DLWLwipSocket *v6; // x0
  GCDAsyncSocket *v7; // x21
  GCDAsyncSocket *v9; // x22

  v3 = -[DLWTcpSocket type](self, "type");
  if ( v3 == 3 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
    if ( !v5 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
      if ( v7 )
      {
        v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
        v4 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket ALPN](v9, "ALPN"));
        objc_release(v9);
      }
      else
      {
        v4 = 0;
      }
      goto LABEL_9;
    }
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
LABEL_8:
    v7 = (GCDAsyncSocket *)v6;
    v4 = objc_retainAutoreleasedReturnValue(-[DLWLwipSocket ALPN](v6, "ALPN"));
LABEL_9:
    objc_release(v7);
LABEL_10:
    objc_release(v5);
    return objc_autoreleaseReturnValue(v4);
  }
  if ( v3 != 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
    if ( !v5 )
    {
      v4 = 0;
      goto LABEL_10;
    }
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
    goto LABEL_8;
  }
  v4 = objc_retain(self->nw_alpn);
  return objc_autoreleaseReturnValue(v4);
}
