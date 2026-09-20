// -[DLWTcpSocket connectedAddress] @ 0x10015b0bc
id __cdecl -[DLWTcpSocket connectedAddress](DLWTcpSocket *self, SEL a2)
{
  int v3; // w0
  DLWLwipSocket *v4; // x19
  NSData *v5; // x20
  DLWLwipSocket *v6; // x0
  GCDAsyncSocket *v7; // x21
  NSData *v8; // x0
  OS_nw_connection *v9; // x19
  OS_nw_connection *v10; // x20
  GCDAsyncSocket *v12; // x22

  v3 = -[DLWTcpSocket type](self, "type");
  if ( v3 <= 2 )
  {
    if ( v3 == 1 )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket nw](self, "nw"));
      objc_release(v9);
      if ( v9 )
      {
        v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket nw](self, "nw"));
        v4 = (DLWLwipSocket *)nw_connection_copy_current_path((nw_connection_t)v10);
        objc_release(v10);
        if ( v4 )
        {
          v7 = (GCDAsyncSocket *)nw_path_copy_effective_remote_endpoint(&v4->super);
          v8 = (NSData *)objc_retainAutoreleasedReturnValue((id)sub_10015B2AC());
          goto LABEL_17;
        }
      }
    }
    else if ( v3 != 2 )
    {
      goto LABEL_8;
    }
    v5 = 0;
    return objc_autoreleaseReturnValue(v5);
  }
  if ( v3 == 3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
    if ( !v4 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
      if ( v7 )
      {
        v12 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
        v5 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket connectedAddress](v12, "connectedAddress"));
        objc_release(v12);
      }
      else
      {
        v5 = 0;
      }
      goto LABEL_18;
    }
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket lwipSocket](self, "lwipSocket"));
    goto LABEL_12;
  }
  if ( v3 == 5 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket tun](self, "tun"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWLwipSocket remoteAddress](v4, "remoteAddress"));
    v8 = (NSData *)objc_retainAutoreleasedReturnValue((id)sub_10015B344());
    goto LABEL_17;
  }
  if ( v3 != 4 )
  {
LABEL_8:
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
    if ( !v4 )
    {
      v5 = 0;
      goto LABEL_19;
    }
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket innerSocket](self, "innerSocket"));
LABEL_12:
    v7 = (GCDAsyncSocket *)v6;
    v8 = objc_retainAutoreleasedReturnValue(-[DLWLwipSocket connectedAddress](v6, "connectedAddress"));
LABEL_17:
    v5 = v8;
LABEL_18:
    objc_release(v7);
    goto LABEL_19;
  }
  v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket quic](self, "quic"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWLwipSocket connectedAddress](v4, "connectedAddress"));
LABEL_19:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
