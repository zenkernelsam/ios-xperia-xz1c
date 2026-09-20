// -[DLWTcpSocket isDeferredTransportDisconnected] @ 0x10015bfe0
bool __cdecl -[DLWTcpSocket isDeferredTransportDisconnected](DLWTcpSocket *self, SEL a2)
{
  int v3; // w0
  unsigned __int8 v4; // w20
  DLWMuxSocket *v5; // x0
  DLWLwipSocket *v6; // x19
  DLWLwipSocket *v7; // x0
  DLWLwipSocket *v8; // x21

  v3 = -[DLWTcpSocket type](self, "type");
  v4 = 1;
  if ( v3 <= 2 )
  {
    if ( v3 )
    {
      if ( v3 == 2 )
      {
        v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
LABEL_8:
        v6 = (DLWLwipSocket *)v5;
        v4 = -[DLWMuxSocket isDisconnected](v5, "isDisconnected");
LABEL_13:
        objc_release(v6);
        return v4;
      }
      return v4;
    }
LABEL_9:
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
    if ( v6 )
      v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
    else
      v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
    v8 = v7;
    v4 = -[DLWLwipSocket isDisconnected](v7, "isDisconnected");
    objc_release(v8);
    goto LABEL_13;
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
