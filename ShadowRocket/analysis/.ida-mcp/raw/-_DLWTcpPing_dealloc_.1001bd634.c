// -[DLWTcpPing dealloc] @ 0x1001bd634
void __cdecl -[DLWTcpPing dealloc](DLWTcpPing *self, SEL a2)
{
  GCDAsyncSocket *v3; // x20
  GCDAsyncSocket *v4; // x20
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTcpPing asyncSocket](self, "asyncSocket"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpPing asyncSocket](self, "asyncSocket"));
    -[GCDAsyncSocket setDelegate:](v4, "setDelegate:", 0);
    objc_release(v4);
    -[DLWTcpPing setAsyncSocket:](self, "setAsyncSocket:", 0);
  }
  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWTcpPing;
  -[DLWTcpPing dealloc](&v5, "dealloc");
}
