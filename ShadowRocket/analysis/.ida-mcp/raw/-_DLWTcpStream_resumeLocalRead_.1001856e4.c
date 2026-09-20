// -[DLWTcpStream resumeLocalRead] @ 0x1001856e4
void __cdecl -[DLWTcpStream resumeLocalRead](DLWTcpStream *self, SEL a2)
{
  NSMutableData *v3; // x20
  NSUInteger v4; // x21
  id v5; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
  v4 = -[NSMutableData length](v3, "length");
  objc_release(v3);
  if ( v4 )
  {
    if ( self->mitmSSLRef )
    {
      -[DLWTcpStream mitmSendPendingData](self, "mitmSendPendingData");
    }
    else
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream takePendingData](self, "takePendingData"));
      -[DLWScriptStream scriptStreamWriteRemoteWithData:](self, "scriptStreamWriteRemoteWithData:", v5);
      objc_release(v5);
    }
  }
  if ( (-[DLWBaseStream flags](self, "flags") & 0x20000000) != 0 )
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xDFFFFFFF);
  -[DLWTcpStream ackTcpRecved:](self, "ackTcpRecved:", 0);
}
