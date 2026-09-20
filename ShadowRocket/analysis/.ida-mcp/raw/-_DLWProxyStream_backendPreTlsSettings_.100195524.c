// -[DLWProxyStream backendPreTlsSettings] @ 0x100195524
id __cdecl -[DLWProxyStream backendPreTlsSettings](DLWProxyStream *self, SEL a2)
{
  NSMutableDictionary *v3; // x19
  NSString *v4; // x21
  DLWRuleManager *v5; // x22
  NSNumber *v6; // x21
  GCDAsyncSocket *v7; // x21
  NSString *v8; // x20
  NSArray *v9; // x21
  _QWORD v11[2]; // [xsp+8h] [xbp-38h] BYREF

  if ( (-[DLWBaseStream flags](self, "flags") & 0x40800) == 0 || (-[DLWBaseStream flags](self, "flags") & 0x10000) != 0 )
  {
    v3 = 0;
  }
  else
  {
    v3 = objc_retainAutoreleasedReturnValue(
           +[NSMutableDictionary dictionaryWithCapacity:](
             &OBJC_CLASS___NSMutableDictionary,
             "dictionaryWithCapacity:",
             3));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
    -[NSMutableDictionary setObject:forKeyedSubscript:](v3, "setObject:forKeyedSubscript:", v4, kCFStreamSSLPeerName);
    objc_release(v4);
    v5 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(
           +[NSNumber numberWithBool:](
             &OBJC_CLASS___NSNumber,
             "numberWithBool:",
             -[DLWRuleManager skipServerCertVerify](v5, "skipServerCertVerify")));
    -[NSMutableDictionary setObject:forKeyedSubscript:](
      v3,
      "setObject:forKeyedSubscript:",
      v6,
      CFSTR("GCDAsyncSocketSSLAllowInsecure"));
    objc_release(v6);
    objc_release(v5);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
    v8 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket ALPN](v7, "ALPN"));
    objc_release(v7);
    if ( (unsigned int)objc_msgSend(CFSTR("h2"), "isEqualToString:", v8) )
    {
      v11[0] = CFSTR("h2");
      v11[1] = CFSTR("http/1.1");
      v9 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v11, 2));
      -[NSMutableDictionary setObject:forKeyedSubscript:](
        v3,
        "setObject:forKeyedSubscript:",
        v9,
        CFSTR("GCDAsyncSocketSSLALPNProtocols"));
      objc_release(v9);
    }
    objc_release(v8);
  }
  return objc_autoreleaseReturnValue(v3);
}
