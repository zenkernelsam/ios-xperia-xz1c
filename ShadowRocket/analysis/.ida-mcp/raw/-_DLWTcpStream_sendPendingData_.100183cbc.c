// -[DLWTcpStream sendPendingData] @ 0x100183cbc
void __cdecl -[DLWTcpStream sendPendingData](DLWTcpStream *self, SEL a2)
{
  NSMutableData *v3; // x20
  NSUInteger v4; // x21
  _BOOL4 v5; // w22
  NSMutableData *v6; // x20
  NSUInteger v7; // x21
  unsigned int v8; // w21
  NSMutableData *v9; // x20
  NSMutableData *v10; // x21
  NSUInteger v11; // x20
  id v12; // x20
  NSMutableData *v13; // x21
  unsigned __int64 v14; // x21
  __int64 v15; // x22
  NSMutableData *v16; // x23
  void *v17; // x24

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream scriptData](self, "scriptData"));
  v4 = -[NSMutableData length](v3, "length");
  objc_release(v3);
  v5 = v4 == 0;
  -[DLWScriptStream sendScriptPendingData](self, "sendScriptPendingData");
  v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream mitmPendingData](self, "mitmPendingData"));
  v7 = -[NSMutableData length](v6, "length");
  objc_release(v6);
  if ( v7 )
  {
    v8 = -[DLWScriptStream isRequestScriptEnabled](self, "isRequestScriptEnabled");
    v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream mitmPendingData](self, "mitmPendingData"));
    if ( v8 )
      -[DLWScriptStream scriptStreamWriteRemoteWithData:](self, "scriptStreamWriteRemoteWithData:", v9);
    else
      -[DLWTcpStream writeRemoteWithData:](self, "writeRemoteWithData:", v9);
    objc_release(v9);
    -[DLWScriptStream setMitmPendingData:](self, "setMitmPendingData:", 0);
    v5 = 0;
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
  v11 = -[NSMutableData length](v10, "length");
  objc_release(v10);
  if ( v11 )
  {
    if ( self->mitmSSLRef )
    {
      -[DLWTcpStream mitmSendPendingData](self, "mitmSendPendingData");
      return;
    }
    if ( -[DLWScriptStream isRequestScriptEnabled](self, "isRequestScriptEnabled") )
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream takePendingData](self, "takePendingData"));
      -[DLWScriptStream scriptStreamWriteRemoteWithData:](self, "scriptStreamWriteRemoteWithData:", v12);
LABEL_25:
      objc_release(v12);
      return;
    }
    if ( v11 <= 0x2000 )
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream takePendingData](self, "takePendingData"));
      if ( -[DLWScriptStream isRequestHeaderRequired](self, "isRequestHeaderRequired") )
        -[DLWScriptStream scriptRequestHeaderWithData:](self, "scriptRequestHeaderWithData:", v12);
      -[DLWTcpStream writeSocketWithData:](self, "writeSocketWithData:", v12);
      goto LABEL_25;
    }
    if ( -[DLWScriptStream isRequestHeaderRequired](self, "isRequestHeaderRequired") )
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
      -[DLWScriptStream scriptRequestHeaderWithData:](self, "scriptRequestHeaderWithData:", v13);
      objc_release(v13);
    }
    v14 = 0;
    v15 = 4096;
    do
    {
      if ( v14 + v15 > v11 )
        v15 = v11 - v14;
      v16 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
      v17 = objc_retainAutoreleasedReturnValue(-[NSMutableData subdataWithRange:](v16, "subdataWithRange:", v14, v15));
      objc_release(v16);
      -[DLWTcpStream writeSocketWithData:](self, "writeSocketWithData:", v17);
      v14 += v15;
      objc_release(v17);
    }
    while ( v14 < v11 );
    -[DLWScriptStream setPendingData:](self, "setPendingData:", 0);
  }
  else if ( v5 )
  {
    -[DLWTcpStream ackTcpRecved:](self, "ackTcpRecved:", 0);
  }
}
