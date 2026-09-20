// -[DLWTestStream startWithAddress:] @ 0x1000531d8
void __cdecl -[DLWTestStream startWithAddress:](DLWTestStream *self, SEL a2, id a3)
{
  id v4; // x19
  DLWChainSocket *v5; // x22
  unsigned __int8 v6; // w23
  DLWNetworkUsage *v7; // x21
  DLWNetworkUsage *v8; // x22
  DLWLogger *v9; // x21
  NSString *v10; // x22
  DLWNetworkUsage *v11; // x20
  DLWNetworkUsage *v12; // x0
  DLWLogger *v13; // x22
  NSString *v14; // x23
  void *v15; // x24
  DLWServer *v16; // x22
  DLWNetworkUsage *v17; // x0
  const __CFString *v18; // x2
  id v19; // [xsp+18h] [xbp-38h] BYREF

  v4 = objc_retain(a3);
  if ( v4 )
  {
    -[DLWTestStream elapsedTime](self, "elapsedTime");
    -[DLWTestStream setLookupTime:](self, "setLookupTime:");
    v5 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
    -[DLWTestStream timeout](self, "timeout");
    v19 = 0;
    v6 = -[DLWChainSocket connectToAddress:withTimeout:error:](v5, "connectToAddress:withTimeout:error:", v4, &v19);
    v7 = (DLWNetworkUsage *)objc_retain(v19);
    objc_release(v5);
    if ( (v6 & 1) != 0 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
      -[DLWNetworkUsage proxy](v8, "proxy");
    }
    else
    {
      if ( byte_100804E10 == 1 )
      {
        v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v14 = objc_retainAutoreleasedReturnValue(-[DLWTestStream info](self, "info"));
        v15 = objc_retainAutoreleasedReturnValue(-[DLWNetworkUsage localizedDescription](v7, "localizedDescription"));
        -[DLWLogger log:format:](v13, "log:format:", 0, CFSTR("%@ connect error => %@"), v14, v15);
        objc_release(v15);
        objc_release(v14);
        objc_release(v13);
      }
      v16 = objc_retainAutoreleasedReturnValue(-[DLWTestStream server](self, "server"));
      -[DLWServer setFails:](v16, "setFails:", (unsigned int)-[DLWServer fails](v16, "fails") + 1);
      objc_release(v16);
      v17 = objc_retainAutoreleasedReturnValue(-[DLWNetworkUsage localizedDescription](v7, "localizedDescription"));
      v8 = v17;
      if ( v17 )
        v18 = (const __CFString *)v17;
      else
        v18 = CFSTR("connect error");
      -[DLWTestStream closeWithReason:](self, "closeWithReason:", v18);
    }
    objc_release(v8);
    v12 = v7;
  }
  else
  {
    if ( byte_100804E10 == 1 )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWTestStream info](self, "info"));
      -[DLWLogger log:format:](v9, "log:format:", 0, CFSTR("%@ connect error => invalid address"), v10);
      objc_release(v10);
      objc_release(v9);
    }
    -[DLWTestStream closeWithReason:](self, "closeWithReason:", CFSTR("invalid address"));
    v11 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage fail](v11, "fail");
    v12 = v11;
  }
  objc_release(v12);
  objc_release(v4);
}
