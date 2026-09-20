// -[DLWHTTP2H1ConnectionWrapper tcpSocketDidDisconnect:withError:] @ 0x1000ee3d4 size=0xc8
void __cdecl -[DLWHTTP2H1ConnectionWrapper tcpSocketDidDisconnect:withError:](
        DLWHTTP2H1ConnectionWrapper *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x19
  DLWHTTP2H1ConnectionWrapperDelegate *v7; // x0
  DLWHTTP2H1ConnectionWrapperDelegate *v8; // x21
  objc_super v9; // [xsp+0h] [xbp-30h] BYREF

  v6 = objc_retain(a4);
  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWHTTP2H1ConnectionWrapper;
  -[DLWHTTP2UpstreamBase tcpSocketDidDisconnect:withError:](&v9, "tcpSocketDidDisconnect:withError:", a3, v6);
  if ( !self->_didNotifyClose )
  {
    self->_didNotifyClose = 1;
    -[DLWHTTP2H1ConnectionWrapper setIsConnected:](self, "setIsConnected:", 0);
    if ( v6 )
      -[DLWHTTP2H1ConnectionWrapper setError:](self, "setError:", v6);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1ConnectionWrapper delegate](self, "delegate"));
    v8 = v7;
    if ( v7 )
      -[DLWHTTP2H1ConnectionWrapperDelegate wrapperDidClose:](v7, "wrapperDidClose:", self);
    objc_release(v8);
  }
  objc_release(v6);
}