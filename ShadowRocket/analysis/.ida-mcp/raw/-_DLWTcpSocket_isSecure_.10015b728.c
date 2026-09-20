// -[DLWTcpSocket isSecure] @ 0x10015b728
bool __cdecl -[DLWTcpSocket isSecure](DLWTcpSocket *self, SEL a2)
{
  int v3; // w0
  unsigned __int8 v4; // w20
  DLWLwipSocket *v5; // x20
  DLWLwipSocket *v6; // x19
  void *v7; // x0
  GCDAsyncSocket *v8; // x21
  GCDAsyncSocket *v9; // x19

  v3 = -[DLWTcpSocket type](self, "type");
  v4 = 1;
  if ( v3 > 2 )
  {
    if ( v3 == 4 )
      return v4;
    if ( v3 != 3 )
      return 0;
    goto LABEL_7;
  }
  if ( !v3 )
  {
LABEL_7:
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
    objc_release(v5);
    if ( v5 )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
      v4 = -[DLWLwipSocket isSecure](v6, "isSecure");
      v7 = v6;
    }
    else
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
      if ( v8 )
      {
        v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
        v4 = -[GCDAsyncSocket isSecure](v9, "isSecure");
        objc_release(v9);
      }
      else
      {
        v4 = 0;
      }
      v7 = v8;
    }
    objc_release(v7);
    return v4;
  }
  if ( v3 != 1 )
    return 0;
  return v4;
}
