// -[DLWTcpStream backendPreTlsSettings] @ 0x100184a74
id __cdecl -[DLWTcpStream backendPreTlsSettings](DLWTcpStream *self, SEL a2)
{
  NSArray *v3; // x21
  NSString *p_isa; // x22
  NSNumber *v5; // x20
  NSMutableDictionary *v6; // x19
  id v7; // x21
  NSNumber *v8; // x21
  DLWRuleManager *v9; // x22
  NSNumber *v10; // x21
  _QWORD v12[2]; // [xsp+8h] [xbp-68h] BYREF
  _QWORD v13[2]; // [xsp+18h] [xbp-58h] BYREF
  _QWORD v14[2]; // [xsp+28h] [xbp-48h] BYREF

  if ( (-[DLWBaseStream flags](self, "flags") & 0x48000) != 0 )
  {
    v13[0] = kCFStreamSSLPeerName;
    v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
    p_isa = (NSString *)&v3->super.isa;
    if ( !v3 )
      p_isa = objc_retainAutoreleasedReturnValue(-[DLWScriptStream destination](self, "destination"));
    v14[0] = p_isa;
    v13[1] = CFSTR("GCDAsyncSocketUseOpenSSLForTLS");
    v5 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
    v14[1] = v5;
    v6 = objc_retainAutoreleasedReturnValue(
           +[NSDictionary dictionaryWithObjects:forKeys:count:](
             &OBJC_CLASS___NSDictionary,
             "dictionaryWithObjects:forKeys:count:",
             v14,
             v13,
             2));
    objc_release(v5);
    if ( !v3 )
      objc_release(p_isa);
    goto LABEL_6;
  }
  if ( !self->mitmSSLRef || (-[DLWBaseStream flags](self, "flags") & 0x10000) != 0 )
  {
    v6 = 0;
    return objc_autoreleaseReturnValue(v6);
  }
  v6 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionaryWithCapacity:](&OBJC_CLASS___NSMutableDictionary, "dictionaryWithCapacity:", 4));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream finalHost](self, "finalHost"));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v6, "setObject:forKeyedSubscript:", v7, kCFStreamSSLPeerName);
  objc_release(v7);
  v8 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
  -[NSMutableDictionary setObject:forKeyedSubscript:](
    v6,
    "setObject:forKeyedSubscript:",
    v8,
    CFSTR("GCDAsyncSocketUseOpenSSLForTLS"));
  objc_release(v8);
  v9 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v10 = objc_retainAutoreleasedReturnValue(
          +[NSNumber numberWithBool:](
            &OBJC_CLASS___NSNumber,
            "numberWithBool:",
            -[DLWRuleManager skipServerCertVerify](v9, "skipServerCertVerify")));
  -[NSMutableDictionary setObject:forKeyedSubscript:](
    v6,
    "setObject:forKeyedSubscript:",
    v10,
    CFSTR("GCDAsyncSocketSSLAllowInsecure"));
  objc_release(v10);
  objc_release(v9);
  if ( (unsigned int)OpenSSLHasALPNProtocol((__int64 *)self->mitmSSLRef, (__int64)"h2", 2) == 1 )
  {
    v12[0] = CFSTR("h2");
    v12[1] = CFSTR("http/1.1");
    v3 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v12, 2));
    -[NSMutableDictionary setObject:forKeyedSubscript:](
      v6,
      "setObject:forKeyedSubscript:",
      v3,
      CFSTR("GCDAsyncSocketSSLALPNProtocols"));
LABEL_6:
    objc_release(v3);
  }
  return objc_autoreleaseReturnValue(v6);
}
