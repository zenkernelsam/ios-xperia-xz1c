// -[DLWTcpSocket clearDeferredTransport] @ 0x10015c210
void __cdecl -[DLWTcpSocket clearDeferredTransport](DLWTcpSocket *self, SEL a2)
{
  int v3; // w0
  DLWMuxSocket *v4; // x20
  DLWMuxSocket *v5; // x20
  DLWQuicSocket *v6; // x20
  DLWLwipSocket *v7; // x20
  GCDAsyncSocket *v8; // x20

  v3 = -[DLWTcpSocket type](self, "type");
  if ( v3 <= 2 )
  {
    if ( v3 )
    {
      if ( v3 == 2 )
      {
        v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
        objc_release(v4);
        if ( v4 )
        {
          v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
          -[DLWTcpSocket setMux:](self, "setMux:", 0);
LABEL_14:
          -[DLWTcpSocket releaseDetachedSocket:disconnect:](self, "releaseDetachedSocket:disconnect:", v5, 0);
          objc_release(v5);
          return;
        }
      }
      return;
    }
LABEL_10:
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
    objc_release(v7);
    if ( v7 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
      -[DLWTcpSocket setLwipSocket:](self, "setLwipSocket:", 0);
    }
    else
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
      objc_release(v8);
      if ( !v8 )
        return;
      v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
      -[DLWTcpSocket setInnerSocket:](self, "setInnerSocket:", 0);
    }
    goto LABEL_14;
  }
  if ( v3 == 3 )
    goto LABEL_10;
  if ( v3 == 4 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
    objc_release(v6);
    if ( v6 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
      -[DLWTcpSocket setQuic:](self, "setQuic:", 0);
      goto LABEL_14;
    }
  }
}
