// -[DLWTcpSocket ensureLwipSocket] @ 0x10015a964
id __cdecl -[DLWTcpSocket ensureLwipSocket](DLWTcpSocket *self, SEL a2)
{
  DLWLwipSocket *lwipSocket; // x0
  DLWServer *v4; // x20
  DLWLowSocket *v5; // x21
  DLWLwipContext *v6; // x22
  OS_dispatch_queue *v7; // x23
  DLWLwipSocket *v8; // x0
  DLWLwipSocket *v9; // x8
  id v10; // x20

  lwipSocket = self->_lwipSocket;
  if ( !lwipSocket )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket server](self, "server"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServer lowSocket](v4, "lowSocket"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket lwipContext](v5, "lwipContext"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket localDelegateQueue](self, "localDelegateQueue"));
    v8 = (DLWLwipSocket *)objc_retainAutoreleasedReturnValue(
                            -[DLWLwipContext socketWithDelegate:delegateQueue:](
                              v6,
                              "socketWithDelegate:delegateQueue:",
                              self,
                              v7));
    v9 = self->_lwipSocket;
    self->_lwipSocket = v8;
    objc_release(v9);
    objc_release(v7);
    objc_release(v6);
    objc_release(v5);
    objc_release(v4);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket localUserData](self, "localUserData"));
    -[DLWLwipSocket setUserData:](self->_lwipSocket, "setUserData:", v10);
    objc_release(v10);
    lwipSocket = self->_lwipSocket;
  }
  return objc_autoreleaseReturnValue(objc_retain(lwipSocket));
}
