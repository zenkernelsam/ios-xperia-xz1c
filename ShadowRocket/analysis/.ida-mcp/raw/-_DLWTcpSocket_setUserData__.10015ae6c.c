// -[DLWTcpSocket setUserData:] @ 0x10015ae6c
void __cdecl -[DLWTcpSocket setUserData:](DLWTcpSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWMuxSocket *v5; // x21
  DLWMuxSocket *v6; // x21
  DLWQuicSocket *v7; // x21
  DLWQuicSocket *v8; // x21
  GCDAsyncSocket *v9; // x21
  GCDAsyncSocket *v10; // x21
  DLWLwipSocket *v11; // x21
  DLWLwipSocket *v12; // x20

  v4 = objc_retain(a3);
  -[DLWTcpSocket setLocalUserData:](self, "setLocalUserData:", v4);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
  objc_release(v5);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
    -[DLWMuxSocket setUserData:](v6, "setUserData:", v4);
    objc_release(v6);
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
  objc_release(v7);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
    -[DLWQuicSocket setUserData:](v8, "setUserData:", v4);
    objc_release(v8);
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
  objc_release(v9);
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
    -[GCDAsyncSocket setUserData:](v10, "setUserData:", v4);
    objc_release(v10);
  }
  v11 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
  objc_release(v11);
  if ( v11 )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
    -[DLWLwipSocket setUserData:](v12, "setUserData:", v4);
    objc_release(v12);
  }
  objc_release(v4);
}
