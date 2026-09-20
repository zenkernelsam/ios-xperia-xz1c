// -[DLWHTTP2UpstreamConnection tcpSocketDidDisconnect:withError:] @ 0x1000fc74c size=0xac
void __cdecl -[DLWHTTP2UpstreamConnection tcpSocketDidDisconnect:withError:](
        DLWHTTP2UpstreamConnection *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x19
  DLWHTTP2UpstreamConnectionDelegate *v7; // x0
  DLWHTTP2UpstreamConnectionDelegate *v8; // x21
  objc_super v9; // [xsp+0h] [xbp-30h] BYREF

  v6 = objc_retain(a4);
  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWHTTP2UpstreamConnection;
  -[DLWHTTP2UpstreamBase tcpSocketDidDisconnect:withError:](&v9, "tcpSocketDidDisconnect:withError:", a3, v6);
  -[DLWHTTP2UpstreamConnection setState:](self, "setState:", 0);
  -[DLWHTTP2UpstreamConnection notifyStateChange](self, "notifyStateChange");
  v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamConnection delegate](self, "delegate"));
  v8 = v7;
  if ( v7 )
    -[DLWHTTP2UpstreamConnectionDelegate connection:didCloseWithError:](v7, "connection:didCloseWithError:", self, v6);
  objc_release(v8);
  objc_release(v6);
}