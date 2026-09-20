// -[DLWStreamRelaySocket connectToAddress:] @ 0x1000fa778
void __cdecl -[DLWStreamRelaySocket connectToAddress:](DLWStreamRelaySocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWChainSocket *v5; // x0
  DLWChainSocket *v6; // x21
  DLWRelaySocketDelegate *v7; // x22
  DLWChainSocket *v8; // x22
  unsigned __int8 v9; // w23
  id v10; // x21
  DLWLogger *v11; // x22
  NSString *v12; // x0
  NSString *v13; // x23
  void *v14; // x24
  id v15; // [xsp+18h] [xbp-38h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket socket](self, "socket"));
  if ( v5 )
  {
    v6 = v5;
    v7 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket delegate](self, "delegate"));
    objc_release(v7);
    objc_release(v6);
    if ( v7 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket socket](self, "socket"));
      v15 = 0;
      v9 = -[DLWChainSocket connectToAddress:withTimeout:error:](
             v8,
             "connectToAddress:withTimeout:error:",
             v4,
             &v15,
             5.0);
      v10 = objc_retain(v15);
      objc_release(v8);
      if ( (v9 & 1) == 0 )
      {
        if ( byte_100804E10 == 1 )
        {
          v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v12 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket socketId](self, "socketId"));
          v13 = v12;
          if ( v10 )
          {
            v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "localizedDescription"));
            -[DLWLogger log:format:](
              v11,
              "log:format:",
              0,
              CFSTR("stream relay socket <%@> connect error => %@"),
              v13,
              v14);
            objc_release(v14);
          }
          else
          {
            -[DLWLogger log:format:](
              v11,
              "log:format:",
              0,
              CFSTR("stream relay socket <%@> connect error => %@"),
              v12,
              CFSTR("unknown"));
          }
          objc_release(v13);
          objc_release(v11);
        }
        -[DLWRelaySocket notifyDelegateDidClose](self, "notifyDelegateDidClose");
        -[DLWStreamRelaySocket close](self, "close");
      }
      objc_release(v10);
    }
  }
  objc_release(v4);
}
