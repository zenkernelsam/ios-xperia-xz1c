// -[DLWStreamRelaySocket connectToHost:port:server:] @ 0x1000fa60c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWStreamRelaySocket connectToHost:port:server:](
        DLWStreamRelaySocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        id a5)
{
  __int64 v6; // x22
  id v8; // x19
  id v9; // x20
  DLWBackend *v10; // x23
  unsigned __int8 v11; // w24
  DLWChainSocket *v12; // x22
  void *v13; // x22
  DLWLogger *v14; // x23
  NSString *v15; // x24

  v6 = a4;
  v8 = objc_retain(a3);
  v9 = objc_retain(a5);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend"));
  v11 = (unsigned __int8)-[DLWBackend backendConnectWithHost:onPort:isConnect:](
                           v10,
                           "backendConnectWithHost:onPort:isConnect:",
                           v8,
                           v6,
                           1);
  objc_release(v10);
  if ( (v11 & 1) != 0 )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket socket](self, "socket"));
    -[DLWChainSocket setServer:](v12, "setServer:", v9);
    objc_release(v12);
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "finalHost"));
    -[DLWRelaySocket lookupHost:port:](self, "lookupHost:port:", v13, objc_msgSend(v9, "finalPort"));
    objc_release(v13);
  }
  else
  {
    if ( byte_100804E10 == 1 )
    {
      v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v15 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket socketId](self, "socketId"));
      -[DLWLogger log:format:](
        v14,
        "log:format:",
        1,
        CFSTR("stream relay socket <%@> backend connect rejected => %@:%hu"),
        v15,
        v8,
        v6);
      objc_release(v15);
      objc_release(v14);
    }
    -[DLWRelaySocket notifyDelegateDidClose](self, "notifyDelegateDidClose");
    -[DLWStreamRelaySocket close](self, "close");
  }
  objc_release(v9);
  objc_release(v8);
}
