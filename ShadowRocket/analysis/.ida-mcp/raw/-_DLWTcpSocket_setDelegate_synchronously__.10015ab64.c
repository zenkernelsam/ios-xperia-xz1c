// -[DLWTcpSocket setDelegate:synchronously:] @ 0x10015ab64
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWTcpSocket setDelegate:synchronously:](DLWTcpSocket *self, SEL a2, id a3, bool a4)
{
  _BOOL8 v4; // x19
  DLWTcpSocket *v7; // x0
  DLWTcpSocket *v8; // x20
  GCDAsyncSocket *v9; // x22
  GCDAsyncSocket *v10; // x22
  DLWLwipSocket *v11; // x22
  DLWLwipSocket *v12; // x22
  OS_dispatch_queue *v13; // x23
  DLWQuicSocket *v14; // x22
  DLWQuicSocket *v15; // x22
  DLWMuxSocket *v16; // x22
  DLWMuxSocket *v17; // x21

  v4 = a4;
  -[DLWTcpSocket setExternalDelegate:](self, "setExternalDelegate:");
  if ( a3 )
    v7 = self;
  else
    v7 = 0;
  v8 = objc_retain(v7);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
  objc_release(v9);
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
    -[GCDAsyncSocket setDelegate:synchronously:](v10, "setDelegate:synchronously:", v8, v4);
    objc_release(v10);
  }
  v11 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
  objc_release(v11);
  if ( v11 )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket localDelegateQueue](self, "localDelegateQueue"));
    -[DLWLwipSocket setDelegate:delegateQueue:](v12, "setDelegate:delegateQueue:", v8, v13);
    objc_release(v13);
    objc_release(v12);
  }
  v14 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
  objc_release(v14);
  if ( v14 )
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
    -[DLWQuicSocket setDelegate:synchronously:](v15, "setDelegate:synchronously:", v8, v4);
    objc_release(v15);
  }
  v16 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
  objc_release(v16);
  if ( v16 )
  {
    v17 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
    -[DLWMuxSocket setDelegate:synchronously:](v17, "setDelegate:synchronously:", v8, v4);
    objc_release(v17);
  }
  objc_release(v8);
}
