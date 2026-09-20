// -[DLWTcpSocket updateInnerSocketDNSLookupPolicy] @ 0x10015aa58
void __cdecl -[DLWTcpSocket updateInnerSocketDNSLookupPolicy](DLWTcpSocket *self, SEL a2)
{
  GCDAsyncSocket *v3; // x20
  _BOOL8 v4; // x20
  GCDAsyncSocket *v5; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = -[DLWTcpSocket type](self, "type") == 3;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
    -[GCDAsyncSocket setDelegateLookupEnabled:](v5, "setDelegateLookupEnabled:", v4);
    objc_release(v5);
  }
}
