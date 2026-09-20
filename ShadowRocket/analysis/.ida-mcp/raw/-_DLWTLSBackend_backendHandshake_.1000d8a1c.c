// -[DLWTLSBackend backendHandshake] @ 0x1000d8a1c size=0x108
bool __cdecl -[DLWTLSBackend backendHandshake](DLWTLSBackend *self, SEL a2)
{
  OpenSSLContext *ossl; // x8
  bool v4; // w20
  __int64 v6; // x20
  NSMutableData *v7; // x21
  void *v8; // x0
  DLWBackendDelegate *v9; // x19
  _QWORD *v10; // [xsp+8h] [xbp-28h] BYREF

  if ( -[DLWTLSBackend handshaked](self, "handshaked") )
    return 1;
  ossl = self->ossl;
  if ( !ossl )
    return 1;
  if ( (unsigned int)sub_10035BF6C(ossl->var0) == 1 )
  {
    v4 = 1;
    -[DLWTLSBackend setHandshaked:](self, "setHandshaked:", 1);
  }
  else
  {
    v10 = 0;
    v6 = sub_10035BAE8(self->ossl->var0);
    sub_1002A3C94(v6, &v10);
    if ( v10 && *v10 )
    {
      v7 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:"));
      v8 = -[NSMutableData mutableBytes](objc_retainAutorelease(v7), "mutableBytes");
      sub_1002A2FF4(v6, v8, *(unsigned int *)v10);
      v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
      -[DLWBackendDelegate writeProxyWithData:startWriting:](v9, "writeProxyWithData:startWriting:", v7, 1);
      objc_release(v9);
      objc_release(v7);
    }
    return 0;
  }
  return v4;
}