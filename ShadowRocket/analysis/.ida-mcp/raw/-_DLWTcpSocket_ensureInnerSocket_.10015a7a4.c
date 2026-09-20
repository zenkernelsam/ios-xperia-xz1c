// -[DLWTcpSocket ensureInnerSocket] @ 0x10015a7a4
id __cdecl -[DLWTcpSocket ensureInnerSocket](DLWTcpSocket *self, SEL a2)
{
  GCDAsyncSocket *innerSocket; // x0
  GCDAsyncSocket *v4; // x20
  OS_dispatch_queue *v5; // x21
  OS_dispatch_queue *v6; // x22
  GCDAsyncSocket *v7; // x0
  GCDAsyncSocket *v8; // x8
  DLWServer *v9; // x20
  DLWServer *v10; // x21
  id v11; // x20

  innerSocket = self->_innerSocket;
  if ( !innerSocket )
  {
    v4 = objc_alloc(&OBJC_CLASS___GCDAsyncSocket);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket localDelegateQueue](self, "localDelegateQueue"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket localSocketQueue](self, "localSocketQueue"));
    v7 = -[GCDAsyncSocket initWithDelegate:delegateQueue:socketQueue:](
           v4,
           "initWithDelegate:delegateQueue:socketQueue:",
           self,
           v5,
           v6);
    v8 = self->_innerSocket;
    self->_innerSocket = v7;
    objc_release(v8);
    objc_release(v6);
    objc_release(v5);
    -[GCDAsyncSocket setPreferOpenSSL:](
      self->_innerSocket,
      "setPreferOpenSSL:",
      -[DLWTcpSocket localPreferOpenSSL](self, "localPreferOpenSSL"));
    -[GCDAsyncSocket setFastOpenEnabled:](
      self->_innerSocket,
      "setFastOpenEnabled:",
      -[DLWTcpSocket localFastOpenEnabled](self, "localFastOpenEnabled"));
    -[GCDAsyncSocket setDelegateLookupEnabled:](
      self->_innerSocket,
      "setDelegateLookupEnabled:",
      -[DLWTcpSocket type](self, "type") == 3);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket server](self, "server"));
    objc_release(v9);
    if ( v9 )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket server](self, "server"));
      v11 = objc_retainAutoreleasedReturnValue(-[DLWServer fragment](v10, "fragment"));
      objc_release(v10);
      if ( objc_msgSend(v11, "count") )
        -[GCDAsyncSocket setFragment:](self->_innerSocket, "setFragment:", v11);
      objc_release(v11);
    }
    innerSocket = self->_innerSocket;
  }
  return objc_autoreleaseReturnValue(objc_retain(innerSocket));
}
