// -[DLWTcpSocket hasDeferredTransport] @ 0x10015bf14
bool __cdecl -[DLWTcpSocket hasDeferredTransport](DLWTcpSocket *self, SEL a2)
{
  int v3; // w0
  bool v4; // w19
  DLWMuxSocket *v5; // x0
  GCDAsyncSocket *v6; // x20
  DLWLwipSocket *v7; // x0

  v3 = -[DLWTcpSocket type](self, "type");
  v4 = 0;
  if ( v3 <= 2 )
  {
    if ( v3 )
    {
      if ( v3 == 2 )
      {
        v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
LABEL_8:
        v6 = (GCDAsyncSocket *)v5;
        v4 = v5 != 0;
LABEL_12:
        objc_release(v6);
        return v4;
      }
      return v4;
    }
LABEL_9:
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
    if ( v6 )
    {
      v4 = 1;
    }
    else
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
      v4 = v7 != 0;
      objc_release(v7);
    }
    goto LABEL_12;
  }
  if ( v3 == 3 )
    goto LABEL_9;
  if ( v3 == 4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
    goto LABEL_8;
  }
  return v4;
}
