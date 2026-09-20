// -[DLWV2raySession kcpSSLStart] @ 0x1001438c8 size=0x2c8
bool __cdecl -[DLWV2raySession kcpSSLStart](DLWV2raySession *self, SEL a2)
{
  id v3; // x20
  void *v4; // x19
  void *v5; // x20
  __int64 v6; // x0
  id v7; // x21
  OpenSSLContext *v8; // x0
  DLWLogger *v9; // x23
  NSString *v10; // x22
  DLWLogger *v11; // x0
  bool v12; // w22
  DLWLogger *v14; // x24
  NSString *v15; // x22
  void *v16; // x24
  unsigned int v17; // w25

  v3 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend"));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "backendTlsSettings"));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKey:", CFSTR("GCDAsyncSocketTLSProfile")));
  v6 = objc_opt_class(&OBJC_CLASS___NSString);
  if ( (objc_opt_isKindOfClass(v5, v6) & 1) != 0 && objc_msgSend(v5, "length") )
    v7 = objc_retain(v5);
  else
    v7 = 0;
  v8 = (OpenSSLContext *)OpenSSLCreateContextWithProfile(0, 1, v7);
  self->kcpSSLRef = v8;
  if ( (unsigned int)OpenSSLSetConnection((__int64)v8, (__int64)self) )
  {
    if ( byte_100804E10 == 1 )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v9, "log:format:", 0, CFSTR("v2ray session <%@> error in SSLSetConnection"), v10);
LABEL_11:
      v11 = (DLWLogger *)v10;
LABEL_12:
      objc_release(v11);
      goto LABEL_13;
    }
    goto LABEL_15;
  }
  if ( (unsigned int)OpenSSLSetIOFuncs((__int64)self->kcpSSLRef, (__int64)sub_100143B90, (__int64)sub_100143BA8) )
  {
    if ( byte_100804E10 == 1 )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v9, "log:format:", 0, CFSTR("v2ray session <%@> error in SSLSetIOFuncs"), v10);
      goto LABEL_11;
    }
LABEL_15:
    v12 = 0;
    goto LABEL_16;
  }
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKey:", kCFStreamSSLPeerName));
  if ( !(unsigned int)SSL_set_tlsext_idna_sni((__int64)self->kcpSSLRef->var0, v9) )
  {
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("GCDAsyncSocketSSLAllowInsecure")));
    v17 = (unsigned int)objc_msgSend(v16, "boolValue");
    objc_release(v16);
    if ( v17 )
      OpenSSLSetVerifyMode(&self->kcpSSLRef->var0);
    v12 = 1;
    goto LABEL_14;
  }
  if ( byte_100804E10 == 1 )
  {
    v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v15 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v14, "log:format:", 0, CFSTR("v2ray session <%@> error in SSLSetPeerDomainName"), v15);
    objc_release(v15);
    v11 = v14;
    goto LABEL_12;
  }
LABEL_13:
  v12 = 0;
LABEL_14:
  objc_release(v9);
LABEL_16:
  objc_release(v7);
  objc_release(v5);
  objc_release(v4);
  return v12;
}