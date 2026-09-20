// -[DLWHTTP2MitmSession coordinator:didConnectToHost:port:] @ 0x1000f4c38 size=0xac
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2MitmSession coordinator:didConnectToHost:port:](
        DLWHTTP2MitmSession *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  __int64 v5; // x21
  id v7; // x19
  DLWHTTP2MitmSessionDelegate *v8; // x0
  DLWHTTP2MitmSessionDelegate *v9; // x22

  v5 = a5;
  v7 = objc_retain(a4);
  if ( !-[DLWHTTP2MitmSession isClosed](self, "isClosed") )
  {
    -[DLWHTTP2MitmSession setIsUpstreamConnecting:](self, "setIsUpstreamConnecting:", 0);
    -[DLWHTTP2MitmSession setIsUpstreamConnected:](self, "setIsUpstreamConnected:", 1);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession delegate](self, "delegate"));
    v9 = v8;
    if ( v8 && (objc_opt_respondsToSelector(v8, "mitmSession:didConnectToUpstreamHost:port:") & 1) != 0 )
      -[DLWHTTP2MitmSessionDelegate mitmSession:didConnectToUpstreamHost:port:](
        v9,
        "mitmSession:didConnectToUpstreamHost:port:",
        self,
        v7,
        v5);
    -[DLWHTTP2MitmSession notifyProcessData](self, "notifyProcessData");
    objc_release(v9);
  }
  objc_release(v7);
}