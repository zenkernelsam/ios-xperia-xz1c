// -[DLWTcpStream tcpSocket:didReadData:withTag:] @ 0x1001851b0
void __cdecl -[DLWTcpStream tcpSocket:didReadData:withTag:](
        DLWTcpStream *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  DLWNetworkUsage *v6; // x20
  DLWNetworkUsage *v7; // x21
  DLWNetworkUsage *v8; // x21
  OpenSSLContext *mitmSSLRef; // x22
  void *v10; // x20
  void *v11; // x3

  v6 = (DLWNetworkUsage *)objc_retain(a4);
  if ( (-[DLWBaseStream flags](self, "flags") & 0x80) == 0 )
  {
    if ( -[DLWTcpStream pcb](self, "pcb") )
    {
      -[DLWScriptStream setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
      -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xF7FFFFFF);
      -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x40);
      if ( (-[DLWBaseStream flags](self, "flags") & 0x2000) != 0 )
      {
        v7 = v6;
        v6 = (DLWNetworkUsage *)objc_retainAutoreleasedReturnValue(-[DLWTcpStream backendReadData:](self, "backendReadData:", v6));
      }
      else
      {
        v7 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
        -[DLWNetworkUsage directInBytes:](v7, "directInBytes:", -[DLWNetworkUsage length](v6, "length"));
      }
      objc_release(v7);
      if ( -[DLWNetworkUsage length](v6, "length") )
      {
        v8 = (DLWNetworkUsage *)objc_retainAutoreleasedReturnValue(-[DLWTcpStream parseResponseWithData:](self, "parseResponseWithData:", v6));
        objc_release(v6);
        if ( -[DLWScriptStream isResponseScriptEnabled](self, "isResponseScriptEnabled") )
        {
          -[DLWScriptStream scriptStreamWriteLocalWithData:](self, "scriptStreamWriteLocalWithData:", v8);
        }
        else
        {
          mitmSSLRef = self->mitmSSLRef;
          v10 = -[DLWNetworkUsage bytes](objc_retainAutorelease(v8), "bytes");
          v11 = -[DLWNetworkUsage length](v8, "length");
          if ( mitmSSLRef )
            -[DLWTcpStream mitmSendToClientWithBytes:length:](self, "mitmSendToClientWithBytes:length:", v10, v11);
          else
            -[DLWTcpStream sendToClientWithBytes:length:](self, "sendToClientWithBytes:length:", v10, v11);
        }
      }
      else
      {
        v8 = v6;
      }
      -[DLWTcpStream readSocketData](self, "readSocketData");
      v6 = v8;
    }
    else
    {
      -[DLWTcpStream close](self, "close");
    }
  }
  objc_release(v6);
}
