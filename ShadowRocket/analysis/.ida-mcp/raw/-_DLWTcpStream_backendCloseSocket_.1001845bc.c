// -[DLWTcpStream backendCloseSocket] @ 0x1001845bc
void __cdecl -[DLWTcpStream backendCloseSocket](DLWTcpStream *self, SEL a2)
{
  DLWBackend *v3; // x20
  DLWBackend *v4; // x20
  DLWChainSocket *v5; // x19

  -[DLWTcpStream discardPendingSocketWrites](self, "discardPendingSocketWrites");
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFFFFFDFF);
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xF7FFFFFF);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    -[DLWBackend setDelegate:](v4, "setDelegate:", 0);
    objc_release(v4);
    -[DLWBaseStream setBackend:](self, "setBackend:", 0);
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
  -[DLWChainSocket closeSocket](v5, "closeSocket");
  objc_release(v5);
}
