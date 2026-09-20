// -[DLWTcpSocket startMuxWithAddress:] @ 0x10015ded0
void __cdecl -[DLWTcpSocket startMuxWithAddress:](DLWTcpSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWMuxSocket *v5; // x21
  DLWServer *v6; // x22
  OS_dispatch_queue *v7; // x23
  DLWMuxSocket *v8; // x21
  _BOOL8 v9; // x21
  DLWMuxSocket *v10; // x22
  id v11; // x21
  DLWMuxSocket *v12; // x22
  DLWMuxSocket *v13; // x20

  v4 = objc_retain(a3);
  -[DLWTcpSocket setType:](self, "setType:", 2);
  v5 = objc_alloc(&OBJC_CLASS___DLWMuxSocket);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket server](self, "server"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegateQueue](self, "delegateQueue"));
  v8 = -[DLWMuxSocket initWithServer:delegate:delegateQueue:](
         v5,
         "initWithServer:delegate:delegateQueue:",
         v6,
         self,
         v7);
  -[DLWTcpSocket setMux:](self, "setMux:", v8);
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
  v9 = -[DLWTcpSocket isDatagram](self, "isDatagram");
  v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
  -[DLWMuxSocket setDatagram:](v10, "setDatagram:", v9);
  objc_release(v10);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket userData](self, "userData"));
  v12 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
  -[DLWMuxSocket setUserData:](v12, "setUserData:", v11);
  objc_release(v12);
  objc_release(v11);
  v13 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket mux](self, "mux"));
  -[DLWMuxSocket connectToAddress:withTimeout:error:](v13, "connectToAddress:withTimeout:error:", v4, 0, -1.0);
  objc_release(v4);
  objc_release(v13);
}
