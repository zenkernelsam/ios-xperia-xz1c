// -[DLWKcpSession connect] @ 0x10016d438 size=0xb4
void __cdecl -[DLWKcpSession connect](DLWKcpSession *self, SEL a2)
{
  DLWMuxSessionDelegate *v3; // x19
  void *v4; // x0

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  if ( -[DLWKcpSession createSocket](self, "createSocket") )
  {
    -[DLWMuxSession setConnected:](self, "setConnected:", 1);
    v4 = -[DLWMuxSession setHandshaked:](self, "setHandshaked:", 1);
    self->flags |= 1u;
    -[DLWKcpSession setLastActive:](self, "setLastActive:", sub_10016CE58(v4));
    -[DLWKcpSession setupTimer](self, "setupTimer");
    -[DLWKcpSession setupReadWriteEvent](self, "setupReadWriteEvent");
    -[DLWKcpSession kcpUpdate](self, "kcpUpdate");
    if ( v3 )
      -[DLWMuxSessionDelegate muxSessionDidHandshake:](v3, "muxSessionDidHandshake:", self);
  }
  else
  {
    -[DLWKcpSession closeWithReason:](self, "closeWithReason:", CFSTR("connect error"));
  }
  objc_release(v3);
}