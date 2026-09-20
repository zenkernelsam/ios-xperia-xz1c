// -[DLWTcpSocket setDelegateQueue:] @ 0x10015ace4
void __cdecl -[DLWTcpSocket setDelegateQueue:](DLWTcpSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWTcpSocketDelegate *v5; // x22
  DLWTcpSocket *v6; // x0
  DLWTcpSocket *v7; // x21
  GCDAsyncSocket *v8; // x22
  GCDAsyncSocket *v9; // x22
  DLWLwipSocket *v10; // x22
  DLWLwipSocket *v11; // x22
  DLWMuxSocket *v12; // x22
  DLWMuxSocket *v13; // x22
  DLWQuicSocket *v14; // x22
  DLWQuicSocket *v15; // x20

  v4 = objc_retain(a3);
  -[DLWTcpSocket setLocalDelegateQueue:](self, "setLocalDelegateQueue:", v4);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket externalDelegate](self, "externalDelegate"));
  if ( v5 )
    v6 = self;
  else
    v6 = 0;
  v7 = objc_retain(v6);
  objc_release(v5);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
  objc_release(v8);
  if ( v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
    -[GCDAsyncSocket setDelegate:delegateQueue:](v9, "setDelegate:delegateQueue:", v7, v4);
    objc_release(v9);
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
  objc_release(v10);
  if ( v10 )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
    -[DLWLwipSocket setDelegate:delegateQueue:](v11, "setDelegate:delegateQueue:", v7, v4);
    objc_release(v11);
  }
  v12 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
  objc_release(v12);
  if ( v12 )
  {
    v13 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
    -[DLWMuxSocket setDelegate:delegateQueue:](v13, "setDelegate:delegateQueue:", v7, v4);
    objc_release(v13);
  }
  v14 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
  objc_release(v14);
  if ( v14 )
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
    -[DLWQuicSocket setDelegate:delegateQueue:](v15, "setDelegate:delegateQueue:", v7, v4);
    objc_release(v15);
  }
  objc_release(v7);
  objc_release(v4);
}
