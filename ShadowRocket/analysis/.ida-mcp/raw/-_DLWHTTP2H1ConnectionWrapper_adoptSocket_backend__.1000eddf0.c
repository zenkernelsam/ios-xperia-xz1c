// -[DLWHTTP2H1ConnectionWrapper adoptSocket:backend:] @ 0x1000eddf0 size=0xc8
void __cdecl -[DLWHTTP2H1ConnectionWrapper adoptSocket:backend:](
        DLWHTTP2H1ConnectionWrapper *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x21
  DLWChainSocket *v7; // x20
  DLWBackend *v8; // x20
  DLWBackend *v9; // x20

  v6 = objc_retain(a4);
  -[DLWHTTP2UpstreamBase setSocket:](self, "setSocket:", a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase socket](self, "socket"));
  -[DLWChainSocket setDelegate:](v7, "setDelegate:", self);
  objc_release(v7);
  -[DLWHTTP2UpstreamBase setBackend:](self, "setBackend:", v6);
  objc_release(v6);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
  objc_release(v8);
  if ( v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
    -[DLWBackend setDelegate:](v9, "setDelegate:", self);
    objc_release(v9);
  }
  -[DLWHTTP2H1ConnectionWrapper setIsConnected:](self, "setIsConnected:", 1);
  -[DLWHTTP2UpstreamBase startReading](self, "startReading");
}