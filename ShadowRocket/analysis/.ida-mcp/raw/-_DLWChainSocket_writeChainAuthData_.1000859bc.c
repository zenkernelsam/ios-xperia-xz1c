// -[DLWChainSocket writeChainAuthData] @ 0x1000859bc size=0x8c
void __cdecl -[DLWChainSocket writeChainAuthData](DLWChainSocket *self, SEL a2)
{
  DLWChainServer *v3; // x20
  DLWTcpSocket *v4; // x19
  id v5; // x21

  v3 = objc_retainAutoreleasedReturnValue(+[DLWChainServer sharedInstance](&OBJC_CLASS___DLWChainServer, "sharedInstance"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWChainServer auth](v3, "auth"));
  -[DLWTcpSocket writeData:withTimeout:tag:](v4, "writeData:withTimeout:tag:", v5, -4, -1.0);
  objc_release(v5);
  objc_release(v4);
  objc_release(v3);
}