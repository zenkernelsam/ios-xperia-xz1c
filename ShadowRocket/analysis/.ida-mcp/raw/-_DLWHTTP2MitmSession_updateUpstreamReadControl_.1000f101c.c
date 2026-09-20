// -[DLWHTTP2MitmSession updateUpstreamReadControl] @ 0x1000f101c size=0xf0
void __cdecl -[DLWHTTP2MitmSession updateUpstreamReadControl](DLWHTTP2MitmSession *self, SEL a2)
{
  NSMutableData *v3; // x20
  NSUInteger v4; // x21
  DLWHTTP2ProxyCoordinator *v5; // x19
  NSMutableData *v6; // x20
  NSUInteger v7; // x21
  DLWHTTP2ProxyCoordinator *v8; // x19

  if ( -[DLWHTTP2MitmSession upstreamReadSuspended](self, "upstreamReadSuspended")
    || (v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession pendingClientData](self, "pendingClientData")),
        v4 = -[NSMutableData length](v3, "length"),
        objc_release(v3),
        v4 < 0x10000) )
  {
    if ( -[DLWHTTP2MitmSession upstreamReadSuspended](self, "upstreamReadSuspended") )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession pendingClientData](self, "pendingClientData"));
      v7 = -[NSMutableData length](v6, "length");
      objc_release(v6);
      if ( v7 <= 0x8000 )
      {
        -[DLWHTTP2MitmSession setUpstreamReadSuspended:](self, "setUpstreamReadSuspended:", 0);
        v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession coordinator](self, "coordinator"));
        -[DLWHTTP2ProxyCoordinator resumeReading](v8, "resumeReading");
        objc_release(v8);
      }
    }
  }
  else
  {
    -[DLWHTTP2MitmSession setUpstreamReadSuspended:](self, "setUpstreamReadSuspended:", 1);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession coordinator](self, "coordinator"));
    -[DLWHTTP2ProxyCoordinator suspendReading](v5, "suspendReading");
    objc_release(v5);
  }
}