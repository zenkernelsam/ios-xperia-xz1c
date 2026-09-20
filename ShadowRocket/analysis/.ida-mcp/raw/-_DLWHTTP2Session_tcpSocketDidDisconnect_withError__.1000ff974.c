// -[DLWHTTP2Session tcpSocketDidDisconnect:withError:] @ 0x1000ff974 size=0xe4
void __cdecl -[DLWHTTP2Session tcpSocketDidDisconnect:withError:](DLWHTTP2Session *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x21
  DLWChainSocket *v8; // x22
  DLWChainSocket *v9; // x22
  DLWChainSocket *v10; // x22
  DLWMuxSessionDelegate *v11; // x22

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Session socket](self, "socket"));
  objc_release(v8);
  if ( v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Session socket](self, "socket"));
    -[DLWChainSocket setDelegate:](v9, "setDelegate:", 0);
    objc_release(v9);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Session socket](self, "socket"));
    -[DLWChainSocket removeSocket:](v10, "removeSocket:", v6);
    objc_release(v10);
    -[DLWHTTP2Session setSocket:](self, "setSocket:", 0);
  }
  v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  -[DLWMuxSessionDelegate muxSessionDidDisconnect:withError:](v11, "muxSessionDidDisconnect:withError:", self, v7);
  objc_release(v7);
  objc_release(v11);
  objc_release(v6);
}