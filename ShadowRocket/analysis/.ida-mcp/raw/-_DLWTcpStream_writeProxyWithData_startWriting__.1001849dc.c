// -[DLWTcpStream writeProxyWithData:startWriting:] @ 0x1001849dc
void __cdecl -[DLWTcpStream writeProxyWithData:startWriting:](DLWTcpStream *self, SEL a2, id a3, bool a4)
{
  id v5; // x19
  DLWChainSocket *v6; // x21
  DLWNetworkUsage *v7; // x20

  v5 = objc_retain(a3);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
  objc_release(v6);
  if ( v6 )
  {
    -[DLWTcpStream enqueueSocketWriteWithData:](self, "enqueueSocketWriteWithData:", v5);
    -[DLWTcpStream readSocketData](self, "readSocketData");
    v7 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyOutBytes:](v7, "proxyOutBytes:", objc_msgSend(v5, "length"));
    objc_release(v7);
  }
  objc_release(v5);
}
