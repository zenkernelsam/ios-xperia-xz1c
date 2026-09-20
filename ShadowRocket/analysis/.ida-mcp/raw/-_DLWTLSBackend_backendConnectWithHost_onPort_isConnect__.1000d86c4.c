// -[DLWTLSBackend backendConnectWithHost:onPort:isConnect:] @ 0x1000d86c4 size=0x210
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWTLSBackend backendConnectWithHost:onPort:isConnect:](
        DLWTLSBackend *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        bool a5)
{
  _BOOL8 v5; // x21
  __int64 v6; // x22
  id v8; // x19
  DLWBackendDelegate *v9; // x21
  char v10; // w22
  DLWBackendDelegate *v11; // x22
  void *v12; // x21
  GCDSSLSessionCache *v13; // x21
  __int64 v14; // x0
  __int64 v15; // x21
  __int64 v16; // x0
  __int64 v17; // x0
  DLWRuleManager *v18; // x21
  bool v19; // w20
  DLWServer *v20; // x21
  unsigned int v21; // w23
  DLWServer *v22; // x0
  DLWServer *v23; // x22
  id v24; // x0

  v5 = a5;
  v6 = a4;
  v8 = objc_retain(a3);
  -[DLWBackend setHost:](self, "setHost:", v8);
  -[DLWBackend setPort:](self, "setPort:", v6);
  -[DLWBackend setIsConnect:](self, "setIsConnect:", v5);
  -[DLWBackend setFlags:](self, "setFlags:", 0);
  if ( !-[DLWBackend tlsWrap](self, "tlsWrap") )
  {
    v20 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v21 = -[DLWServer supportsPlugin](v20, "supportsPlugin");
    objc_release(v20);
    v22 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v23 = v22;
    if ( v21 )
      v24 = objc_retainAutoreleasedReturnValue(-[DLWServer backendPluginTlsSettings](v22, "backendPluginTlsSettings"));
    else
      v24 = objc_retainAutoreleasedReturnValue(-[DLWServer backendTlsSettings](v22, "backendTlsSettings"));
    v12 = v24;
    objc_release(v23);
    goto LABEL_11;
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
  v10 = objc_opt_respondsToSelector(v9, "backendPreTlsSettings");
  objc_release(v9);
  if ( (v10 & 1) != 0 )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWBackendDelegate backendPreTlsSettings](v11, "backendPreTlsSettings"));
    objc_release(v11);
    if ( v12 )
    {
LABEL_11:
      v19 = -[DLWTLSBackend startTLS:](self, "startTLS:", v12);
      objc_release(v12);
      goto LABEL_12;
    }
  }
  if ( !self->ossl )
  {
    v13 = objc_retainAutoreleasedReturnValue(+[GCDSSLSessionCache sharedInstance](&OBJC_CLASS___GCDSSLSessionCache, "sharedInstance"));
    self->ossl = -[GCDSSLSessionCache contextRef](v13, "contextRef");
    objc_release(v13);
    v14 = sub_1002A3C54();
    v15 = sub_1002A2DDC(v14);
    v16 = sub_1002A3C54();
    v17 = sub_1002A2DDC(v16);
    sub_10035B988(self->ossl->var0, v15, v17);
  }
  v18 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  -[DLWRuleManager skipServerCertVerify](v18, "skipServerCertVerify");
  objc_release(v18);
  OpenSSLSetVerifyMode(&self->ossl->var0);
  SSL_set_tlsext_idna_sni((__int64)self->ossl->var0, v8);
  v19 = 1;
LABEL_12:
  objc_release(v8);
  return v19;
}