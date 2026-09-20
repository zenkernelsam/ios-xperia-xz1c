// -[DLWHTTP2UpstreamBase tcpSocketDidDisconnect:withError:] @ 0x100081634 size=0xf0
void __cdecl -[DLWHTTP2UpstreamBase tcpSocketDidDisconnect:withError:](
        DLWHTTP2UpstreamBase *self,
        SEL a2,
        id a3,
        id a4)
{
  id v5; // x19
  DLWChainSocket *v6; // x21
  DLWChainSocket *v7; // x21
  DLWChainSocket *v8; // x21
  DLWBackend *v9; // x21
  DLWBackend *v10; // x21

  v5 = objc_retain(a3);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase socket](self, "socket"));
  objc_release(v6);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase socket](self, "socket"));
    -[DLWChainSocket setDelegate:](v7, "setDelegate:", 0);
    objc_release(v7);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase socket](self, "socket"));
    -[DLWChainSocket removeSocket:](v8, "removeSocket:", v5);
    objc_release(v8);
    -[DLWHTTP2UpstreamBase setSocket:](self, "setSocket:", 0);
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
  objc_release(v9);
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
    -[DLWBackend setDelegate:](v10, "setDelegate:", 0);
    objc_release(v10);
    -[DLWHTTP2UpstreamBase setBackend:](self, "setBackend:", 0);
  }
  objc_release(v5);
}