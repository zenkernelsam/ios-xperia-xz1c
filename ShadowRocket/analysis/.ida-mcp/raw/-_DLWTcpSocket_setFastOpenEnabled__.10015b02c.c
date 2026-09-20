// -[DLWTcpSocket setFastOpenEnabled:] @ 0x10015b02c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWTcpSocket setFastOpenEnabled:](DLWTcpSocket *self, SEL a2, bool a3)
{
  _BOOL8 v3; // x19
  GCDAsyncSocket *v5; // x21
  GCDAsyncSocket *v6; // x20

  v3 = a3;
  -[DLWTcpSocket setLocalFastOpenEnabled:](self, "setLocalFastOpenEnabled:");
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
  objc_release(v5);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
    -[GCDAsyncSocket setFastOpenEnabled:](v6, "setFastOpenEnabled:", v3);
    objc_release(v6);
  }
}
