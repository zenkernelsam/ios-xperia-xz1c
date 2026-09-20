// -[DLWTcpPing didResoleAddress:stateIndex:] @ 0x1001bd964
void __cdecl -[DLWTcpPing didResoleAddress:stateIndex:](DLWTcpPing *self, SEL a2, id a3, int a4)
{
  id v6; // x0
  void *v7; // x19
  GCDAsyncSocket *v8; // x21
  OS_dispatch_queue *v9; // x22
  OS_dispatch_queue *v10; // x23
  GCDAsyncSocket *v11; // x21
  GCDAsyncSocket *v12; // x21
  DLWTcpPingDelegate *v13; // x21

  v6 = objc_retain(a3);
  v7 = v6;
  if ( self->stateIndex == a4 )
  {
    if ( !v6 )
      goto LABEL_4;
    -[DLWTcpPing setSequenceNumber:](
      self,
      "setSequenceNumber:",
      (char *)-[DLWTcpPing sequenceNumber](self, "sequenceNumber") + 1);
    -[DLWTcpPing setStartedTime:](self, "setStartedTime:", CFAbsoluteTimeGetCurrent());
    v8 = objc_alloc(&OBJC_CLASS___GCDAsyncSocket);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpPing queue](self, "queue"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpPing queue](self, "queue"));
    v11 = -[GCDAsyncSocket initWithDelegate:delegateQueue:socketQueue:](
            v8,
            "initWithDelegate:delegateQueue:socketQueue:",
            self,
            v9,
            v10);
    -[DLWTcpPing setAsyncSocket:](self, "setAsyncSocket:", v11);
    objc_release(v11);
    objc_release(v10);
    objc_release(v9);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWTcpPing asyncSocket](self, "asyncSocket"));
    LOBYTE(v9) = -[GCDAsyncSocket connectToAddress:withTimeout:error:](
                   v12,
                   "connectToAddress:withTimeout:error:",
                   v7,
                   0,
                   3.0);
    objc_release(v12);
    if ( ((unsigned __int8)v9 & 1) == 0 )
    {
LABEL_4:
      v13 = objc_retainAutoreleasedReturnValue(-[DLWTcpPing delegate](self, "delegate"));
      -[DLWTcpPingDelegate tcpPing:didFinishWithSuccess:](v13, "tcpPing:didFinishWithSuccess:", self, 0);
      objc_release(v13);
    }
  }
  objc_release(v7);
}
