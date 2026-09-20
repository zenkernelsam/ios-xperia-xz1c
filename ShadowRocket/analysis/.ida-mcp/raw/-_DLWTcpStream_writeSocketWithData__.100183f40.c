// -[DLWTcpStream writeSocketWithData:] @ 0x100183f40
void __cdecl -[DLWTcpStream writeSocketWithData:](DLWTcpStream *self, SEL a2, id a3)
{
  id v4; // x20
  DLWNetworkUsage *v5; // x21
  DLWBackend *v6; // x21
  char v7; // w22
  DLWBackend *v8; // x21
  void *v9; // x22
  DLWChainSocket *v10; // x21
  unsigned __int8 v11; // w22

  v4 = objc_retain(a3);
  -[DLWScriptStream setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  if ( (-[DLWBaseStream flags](self, "flags") & 0x2000) == 0 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage directOutBytes:](v5, "directOutBytes:", objc_msgSend(v4, "length"));
LABEL_7:
    objc_release(v5);
    goto LABEL_8;
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
  v7 = objc_opt_respondsToSelector(v6, "backendWriteData:");
  objc_release(v6);
  if ( (v7 & 1) != 0 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendWriteData:](v8, "backendWriteData:", v4));
    objc_release(v4);
    objc_release(v8);
    v4 = v9;
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
  v11 = -[DLWChainSocket supportsMux](v10, "supportsMux");
  objc_release(v10);
  if ( (v11 & 1) == 0 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyOutBytes:](v5, "proxyOutBytes:", objc_msgSend(v4, "length"));
    goto LABEL_7;
  }
LABEL_8:
  -[DLWTcpStream enqueueSocketWriteWithData:](self, "enqueueSocketWriteWithData:", v4);
  objc_release(v4);
}
