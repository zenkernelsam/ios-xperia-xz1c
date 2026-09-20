// -[DLWTcpStream processLocalData:] @ 0x1001811e4
void __cdecl -[DLWTcpStream processLocalData:](DLWTcpStream *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableData *v5; // x21
  NSUInteger v6; // x22
  DLWHTTP2MitmSession *v7; // x21

  v4 = objc_retain(a3);
  if ( (-[DLWBaseStream flags](self, "flags") & 0x30000000) != 0 )
  {
    -[DLWScriptStream appendPendingData:](self, "appendPendingData:", v4);
    goto LABEL_3;
  }
  if ( !self->mitmSSLRef && -[DLWScriptStream isRequestScriptEnabled](self, "isRequestScriptEnabled") )
  {
LABEL_6:
    -[DLWScriptStream scriptStreamWriteRemoteWithData:](self, "scriptStreamWriteRemoteWithData:", v4);
    goto LABEL_3;
  }
  if ( (-[DLWBaseStream flags](self, "flags") & 0x200) == 0 )
  {
    -[DLWScriptStream appendPendingData:](self, "appendPendingData:", v4);
    if ( !self->mitmSSLRef )
      goto LABEL_3;
    if ( (-[DLWBaseStream flags](self, "flags") & 0x2000000) == 0 )
    {
      -[DLWTcpStream mitmSSLHandshake](self, "mitmSSLHandshake");
      goto LABEL_3;
    }
    if ( !-[DLWScriptStream isRequestScriptEnabled](self, "isRequestScriptEnabled") )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream http2Session](self, "http2Session"));
      objc_release(v7);
      if ( !v7 )
        goto LABEL_3;
    }
LABEL_13:
    -[DLWTcpStream mitmSendPendingData](self, "mitmSendPendingData");
    goto LABEL_3;
  }
  if ( self->mitmSSLRef )
  {
    -[DLWScriptStream appendPendingData:](self, "appendPendingData:", v4);
    goto LABEL_13;
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
  v6 = -[NSMutableData length](v5, "length");
  objc_release(v5);
  if ( v6 )
  {
    -[DLWScriptStream appendPendingData:](self, "appendPendingData:", v4);
    -[DLWTcpStream sendPendingData](self, "sendPendingData");
    goto LABEL_3;
  }
  if ( -[DLWScriptStream isRequestScriptEnabled](self, "isRequestScriptEnabled") )
    goto LABEL_6;
  if ( -[DLWScriptStream isRequestHeaderRequired](self, "isRequestHeaderRequired") )
    -[DLWScriptStream scriptRequestHeaderWithData:](self, "scriptRequestHeaderWithData:", v4);
  -[DLWTcpStream writeSocketWithData:](self, "writeSocketWithData:", v4);
LABEL_3:
  objc_release(v4);
}
