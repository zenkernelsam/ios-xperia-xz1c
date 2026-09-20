// -[DLWHTTP2UpstreamBase disconnect] @ 0x100080f7c
void __cdecl -[DLWHTTP2UpstreamBase disconnect](DLWHTTP2UpstreamBase *self, SEL a2)
{
  DLWChainSocket *v3; // x20
  DLWChainSocket *v4; // x20
  DLWChainSocket *v5; // x20
  DLWBackend *v6; // x20
  DLWBackend *v7; // x20

  if ( !-[DLWHTTP2UpstreamBase closed](self, "closed") )
  {
    -[DLWHTTP2UpstreamBase setClosed:](self, "setClosed:", 1);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase socket](self, "socket"));
    objc_release(v3);
    if ( v3 )
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase socket](self, "socket"));
      -[DLWChainSocket setDelegate:](v4, "setDelegate:", 0);
      objc_release(v4);
      v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase socket](self, "socket"));
      -[DLWChainSocket teardown](v5, "teardown");
      objc_release(v5);
      -[DLWHTTP2UpstreamBase setSocket:](self, "setSocket:", 0);
    }
    v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
    objc_release(v6);
    if ( v6 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
      -[DLWBackend setDelegate:](v7, "setDelegate:", 0);
      objc_release(v7);
      -[DLWHTTP2UpstreamBase setBackend:](self, "setBackend:", 0);
    }
  }
}
