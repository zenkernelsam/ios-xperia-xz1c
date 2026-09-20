// -[DLWChainSocket removeSocket:] @ 0x1000822c0 size=0x158
bool __cdecl -[DLWChainSocket removeSocket:](DLWChainSocket *self, SEL a2, id a3)
{
  DLWChainSocket *v4; // x0
  DLWChainSocket *v5; // x19
  void *v6; // x21
  NSMutableDictionary *v7; // x22
  DLWLogger *v8; // x22
  id v9; // x23
  NSMutableDictionary *v10; // x21
  void *v11; // x22
  bool v12; // w20

  v4 = (DLWChainSocket *)objc_retain(a3);
  v5 = v4;
  if ( v4 == self )
  {
    -[DLWChainSocket teardown](self, "teardown");
LABEL_11:
    v12 = 1;
    goto LABEL_12;
  }
  if ( v4 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket userData](v4, "userData"));
    if ( v6 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket sockets](self, "sockets"));
      -[NSMutableDictionary removeObjectForKey:](v7, "removeObjectForKey:", v6);
      objc_release(v7);
      if ( byte_100804E10 == 1 )
      {
        v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v9 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket uuid](self, "uuid"));
        -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("chain socket <%@> remove closed socket => %@"), v9, v6);
        objc_release(v9);
        objc_release(v8);
      }
    }
    -[DLWChainSocket invalidateForFinalRelease](v5, "invalidateForFinalRelease");
    objc_release(v6);
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket sockets](self, "sockets"));
  v11 = -[NSMutableDictionary count](v10, "count");
  objc_release(v10);
  if ( !v11 )
  {
    -[DLWChainSocket setLastDelegate:](self, "setLastDelegate:", 0);
    goto LABEL_11;
  }
  v12 = 0;
LABEL_12:
  objc_release(v5);
  return v12;
}