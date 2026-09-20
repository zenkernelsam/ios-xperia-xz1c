// -[DLWChainSocket chainConnectToHost:onPort:withTimeout:error:] @ 0x100083940 size=0x238
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWChainSocket chainConnectToHost:onPort:withTimeout:error:](
        DLWChainSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        double a5,
        id *a6)
{
  __int64 v8; // x22
  id v10; // x19
  DLWTcpSocket *v11; // x23
  DLWTcpSocketDelegate *v12; // x24
  DLWTcpSocket *v13; // x23
  DLWTcpSocket *v14; // x23
  DLWTcpSocket *v15; // x23
  DLWChainServer *v16; // x24
  NSString *v17; // x23
  DLWChainServer *v18; // x25
  void *v19; // x24
  DLWLogger *v20; // x25
  id v21; // x26
  DLWTcpSocket *v22; // x21
  unsigned __int8 v23; // w20

  v8 = a4;
  v10 = objc_retain(a3);
  -[DLWChainSocket setLastRemoteHost:](self, "setLastRemoteHost:", v10);
  -[DLWChainSocket setLastRemotePort:](self, "setLastRemotePort:", v8);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  v12 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegate](v11, "delegate"));
  -[DLWChainSocket setLastDelegate:](self, "setLastDelegate:", v12);
  objc_release(v12);
  objc_release(v11);
  v13 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  -[DLWTcpSocket synchronouslySetDelegate:](v13, "synchronouslySetDelegate:", self);
  objc_release(v13);
  -[DLWChainSocket setSupportsChain:](self, "setSupportsChain:", 1);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  -[DLWTcpSocket setType:](v14, "setType:", 0);
  objc_release(v14);
  v15 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  -[DLWTcpSocket setFastOpenEnabled:](v15, "setFastOpenEnabled:", 0);
  objc_release(v15);
  v16 = objc_retainAutoreleasedReturnValue(+[DLWChainServer sharedInstance](&OBJC_CLASS___DLWChainServer, "sharedInstance"));
  v17 = objc_retainAutoreleasedReturnValue(-[DLWChainServer host](v16, "host"));
  objc_release(v16);
  v18 = objc_retainAutoreleasedReturnValue(+[DLWChainServer sharedInstance](&OBJC_CLASS___DLWChainServer, "sharedInstance"));
  v19 = (void *)-[DLWChainServer port](v18, "port");
  objc_release(v18);
  if ( byte_100804E10 == 1 )
  {
    v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v21 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket uuid](self, "uuid"));
    -[DLWLogger log:format:](
      v20,
      "log:format:",
      3,
      CFSTR("chain socket <%@> chain proxy %@:%hu => %@:%hu"),
      v21,
      v10,
      v8,
      v17,
      v19);
    objc_release(v21);
    objc_release(v20);
  }
  v22 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  v23 = -[DLWTcpSocket connectToHost:onPort:withTimeout:error:](
          v22,
          "connectToHost:onPort:withTimeout:error:",
          v17,
          v19,
          a6,
          a5);
  objc_release(v22);
  objc_release(v17);
  objc_release(v10);
  return v23;
}