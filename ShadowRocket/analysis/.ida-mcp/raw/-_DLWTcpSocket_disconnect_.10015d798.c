// -[DLWTcpSocket disconnect] @ 0x10015d798
void __cdecl -[DLWTcpSocket disconnect](DLWTcpSocket *self, SEL a2)
{
  int v3; // w0
  DLWQuicSocket *v4; // x0
  DLWLwipSocket *v5; // x20
  GCDAsyncSocket *v6; // x20
  DLWQuicSocket *v7; // x19

  v3 = -[DLWTcpSocket type](self, "type");
  if ( v3 > 2 )
  {
    if ( v3 != 3 )
    {
      if ( v3 != 4 )
      {
        if ( v3 == 5 )
        {
          -[DLWTcpSocket tun_closeWithReason:](self, "tun_closeWithReason:", CFSTR("tun disconnect"));
          return;
        }
        goto LABEL_11;
      }
      v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
LABEL_14:
      v7 = v4;
      -[DLWQuicSocket disconnect](v4, "disconnect");
      objc_release(v7);
      return;
    }
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
    objc_release(v5);
    if ( v5 )
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
      goto LABEL_14;
    }
    goto LABEL_11;
  }
  if ( v3 != 1 )
  {
    if ( v3 == 2 )
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
      goto LABEL_14;
    }
LABEL_11:
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
    objc_release(v6);
    if ( !v6 )
      return;
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
    goto LABEL_14;
  }
  -[DLWTcpSocket nw_closeWithReason:](self, "nw_closeWithReason:", CFSTR("nw disconnect"));
}
