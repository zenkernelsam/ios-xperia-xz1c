// -[DLWTcpStream socketDidConnect] @ 0x100184814
void __cdecl -[DLWTcpStream socketDidConnect](DLWTcpStream *self, SEL a2)
{
  NSMutableData *v3; // x20
  NSMutableData *v4; // x20
  DLWChainSocket *v5; // x20
  unsigned __int8 v6; // w21

  if ( (-[DLWBaseStream flags](self, "flags") & 0x80) == 0 )
  {
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xF7FFFFFF);
    -[DLWTcpStream sendContinueMessage](self, "sendContinueMessage");
    if ( (-[DLWBaseStream flags](self, "flags") & 0x1000) != 0 || self->mitmSSLRef )
      -[DLWScriptStream startScriptStream](self, "startScriptStream");
    if ( !-[DLWTcpStream pcb](self, "pcb") )
    {
      -[DLWTcpStream close](self, "close");
      return;
    }
    if ( (-[DLWBaseStream flags](self, "flags") & 0x2000) != 0 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
      v6 = -[DLWChainSocket underlying](v5, "underlying");
      objc_release(v5);
      if ( (v6 & 1) == 0 )
      {
        -[DLWTcpStream backendHandshake](self, "backendHandshake");
LABEL_19:
        -[DLWTcpStream readSocketData](self, "readSocketData");
        return;
      }
    }
    else
    {
      -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x200);
      v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream mitmPendingData](self, "mitmPendingData"));
      objc_release(v3);
      if ( v3 )
      {
        v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream mitmPendingData](self, "mitmPendingData"));
        -[DLWScriptStream setMitmPendingData:](self, "setMitmPendingData:", 0);
        if ( -[DLWScriptStream isRequestScriptEnabled](self, "isRequestScriptEnabled") )
        {
          -[DLWScriptStream scriptStreamWriteRemoteWithData:](self, "scriptStreamWriteRemoteWithData:", v4);
        }
        else
        {
          if ( -[DLWScriptStream isRequestHeaderRequired](self, "isRequestHeaderRequired") )
            -[DLWScriptStream scriptRequestHeaderWithData:](self, "scriptRequestHeaderWithData:", v4);
          -[DLWTcpStream writeSocketWithData:](self, "writeSocketWithData:", v4);
        }
        objc_release(v4);
      }
    }
    -[DLWTcpStream sendPendingData](self, "sendPendingData");
    goto LABEL_19;
  }
}
