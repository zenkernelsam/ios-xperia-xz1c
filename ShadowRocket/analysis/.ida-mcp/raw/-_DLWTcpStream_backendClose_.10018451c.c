// -[DLWTcpStream backendClose] @ 0x10018451c
void __cdecl -[DLWTcpStream backendClose](DLWTcpStream *self, SEL a2)
{
  DLWChainSocket *v3; // x20
  DLWBackend *v4; // x20
  DLWBackend *v5; // x20

  -[DLWTcpStream discardPendingSocketWrites](self, "discardPendingSocketWrites");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
  -[DLWChainSocket teardown](v3, "teardown");
  objc_release(v3);
  -[DLWBaseStream setRemote:](self, "setRemote:", 0);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
  objc_release(v4);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    -[DLWBackend setDelegate:](v5, "setDelegate:", 0);
    objc_release(v5);
    -[DLWBaseStream setBackend:](self, "setBackend:", 0);
  }
}
