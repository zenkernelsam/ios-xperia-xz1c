// -[DLWTcpSocket disconnectDeferredTransport] @ 0x10015c0c0
void __cdecl -[DLWTcpSocket disconnectDeferredTransport](DLWTcpSocket *self, SEL a2)
{
  int v3; // w0
  DLWMuxSocket *v4; // x20
  DLWMuxSocket *v5; // x0
  DLWQuicSocket *v6; // x20
  DLWLwipSocket *v7; // x20
  DLWLwipSocket *v8; // x20
  GCDAsyncSocket *v9; // x20
  DLWMuxSocket *v10; // x19

  v3 = -[DLWTcpSocket type](self, "type");
  if ( v3 <= 2 )
  {
    if ( v3 )
    {
      if ( v3 == 2 )
      {
        v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
        -[DLWMuxSocket synchronouslySetDelegate:](v4, "synchronouslySetDelegate:", self);
        objc_release(v4);
        v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
LABEL_12:
        v10 = v5;
        -[DLWMuxSocket disconnect](v5, "disconnect");
        objc_release(v10);
        return;
      }
      return;
    }
LABEL_8:
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
    objc_release(v7);
    if ( v7 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
      -[DLWLwipSocket synchronouslySetDelegate:](v8, "synchronouslySetDelegate:", self);
      objc_release(v8);
      v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
    }
    else
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
      -[GCDAsyncSocket synchronouslySetDelegate:](v9, "synchronouslySetDelegate:", self);
      objc_release(v9);
      v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
    }
    goto LABEL_12;
  }
  if ( v3 == 3 )
    goto LABEL_8;
  if ( v3 == 4 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
    -[DLWQuicSocket synchronouslySetDelegate:](v6, "synchronouslySetDelegate:", self);
    objc_release(v6);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
    goto LABEL_12;
  }
}
