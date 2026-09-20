// -[DLWTcpPing disconnect] @ 0x1001bdba8
void __cdecl -[DLWTcpPing disconnect](DLWTcpPing *self, SEL a2)
{
  GCDAsyncSocket *v3; // x20
  GCDAsyncSocket *v4; // x20

  ++self->stateIndex;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWTcpPing asyncSocket](self, "asyncSocket"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpPing asyncSocket](self, "asyncSocket"));
    -[GCDAsyncSocket setDelegate:](v4, "setDelegate:", 0);
    objc_release(v4);
    -[DLWTcpPing setAsyncSocket:](self, "setAsyncSocket:", 0);
  }
}
