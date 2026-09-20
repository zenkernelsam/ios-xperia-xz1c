// -[DLWV2raySession tcpSocketDidDisconnect:withError:] @ 0x1001429c8 size=0x110
void __cdecl -[DLWV2raySession tcpSocketDidDisconnect:withError:](DLWV2raySession *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  DLWChainSocket *v8; // x22
  DLWChainSocket *v9; // x22
  DLWChainSocket *v10; // x22
  unsigned int v11; // w23
  DLWMuxSessionDelegate *v12; // x0
  DLWMuxSessionDelegate *v13; // x22

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession socket](self, "socket"));
  objc_release(v8);
  if ( v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession socket](self, "socket"));
    -[DLWChainSocket setDelegate:](v9, "setDelegate:", 0);
    objc_release(v9);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession socket](self, "socket"));
    -[DLWChainSocket removeSocket:](v10, "removeSocket:", v6);
    objc_release(v10);
    -[DLWV2raySession setSocket:](self, "setSocket:", 0);
  }
  -[DLWMuxSession setCloseWait:](self, "setCloseWait:", 0);
  v11 = -[DLWV2raySession sessionCloseRequested](self, "sessionCloseRequested");
  v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  v13 = v12;
  if ( v11 )
    -[DLWMuxSessionDelegate muxSessionDidCloseWait:](v12, "muxSessionDidCloseWait:", self);
  else
    -[DLWMuxSessionDelegate muxSessionDidDisconnect:withError:](v12, "muxSessionDidDisconnect:withError:", self, v7);
  objc_release(v13);
  objc_release(v7);
  objc_release(v6);
}