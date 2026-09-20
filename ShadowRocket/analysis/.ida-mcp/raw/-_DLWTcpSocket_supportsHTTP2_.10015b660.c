// -[DLWTcpSocket supportsHTTP2] @ 0x10015b660
bool __cdecl -[DLWTcpSocket supportsHTTP2](DLWTcpSocket *self, SEL a2)
{
  unsigned int v3; // w0
  DLWLwipSocket *v4; // x19
  DLWLwipSocket *v5; // x19
  unsigned __int8 v6; // w20
  GCDAsyncSocket *v7; // x21

  v3 = -[DLWTcpSocket type](self, "type");
  if ( v3 != 3 && v3 )
    return 0;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
  objc_release(v4);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
    v6 = -[DLWLwipSocket isSecure](v5, "isSecure");
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
    if ( v5 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
      v6 = -[GCDAsyncSocket supportsHTTP2](v7, "supportsHTTP2");
      objc_release(v7);
    }
    else
    {
      v6 = 0;
    }
  }
  objc_release(v5);
  return v6;
}
