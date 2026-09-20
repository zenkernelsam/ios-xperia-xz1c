// -[DLWChainTransport switchToHTTP2IfPossible] @ 0x10002be04
bool __cdecl -[DLWChainTransport switchToHTTP2IfPossible](DLWChainTransport *self, SEL a2)
{
  DLWBackend *v3; // x0
  DLWChainSocket *v4; // x20
  id v5; // x21
  DLWBackend *v6; // x22
  unsigned int v7; // w23
  DLWLogger *v8; // x20
  id v9; // x21
  DLWBackend *v10; // x22
  DLWServer *v11; // x23
  id v12; // x24
  bool v13; // w19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
  if ( v3 )
  {
    v4 = (DLWChainSocket *)v3;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport socket](self, "socket"));
    if ( ((unsigned int)objc_msgSend(v5, "supportsHTTP2") & 1) == 0 )
    {
      objc_release(v5);
      v13 = 0;
LABEL_9:
      objc_release(v4);
      return v13;
    }
    v6 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
    v7 = -[DLWBackend canSwitchToHTTP2](v6, "canSwitchToHTTP2");
    objc_release(v6);
    objc_release(v5);
    objc_release(v4);
    if ( v7 )
    {
      if ( byte_100804E10 == 1 )
      {
        v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v9 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport uuid](self, "uuid"));
        v10 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
        v11 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](v10, "server"));
        v12 = objc_retainAutoreleasedReturnValue(-[DLWServer localizedDescription](v11, "localizedDescription"));
        -[DLWLogger log:format:](
          v8,
          "log:format:",
          3,
          CFSTR("chain socket <%@> proxy pass switch to http2 => %@"),
          v9,
          v12);
        objc_release(v12);
        objc_release(v11);
        objc_release(v10);
        objc_release(v9);
        objc_release(v8);
      }
      v4 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport chainSocket](self, "chainSocket"));
      -[DLWChainSocket switchToHTTP2](v4, "switchToHTTP2");
      v13 = 1;
      goto LABEL_9;
    }
  }
  return 0;
}
