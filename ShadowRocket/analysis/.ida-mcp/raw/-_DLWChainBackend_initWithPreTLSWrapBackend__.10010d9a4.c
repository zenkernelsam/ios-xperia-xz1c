// -[DLWChainBackend initWithPreTLSWrapBackend:] @ 0x10010d9a4 size=0x11c
DLWChainBackend *__cdecl -[DLWChainBackend initWithPreTLSWrapBackend:](DLWChainBackend *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x21
  void *v6; // x22
  DLWChainBackend *v7; // x20
  DLWTLSBackend *v8; // x21
  void *v9; // x22
  DLWTLSBackend *v10; // x21
  objc_super v12; // [xsp+0h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "server"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "delegate"));
  v12.receiver = self;
  v12.super_class = (Class)&OBJC_CLASS___DLWChainBackend;
  v7 = -[DLWBackend initWithServer:delegate:](&v12, "initWithServer:delegate:", v5, v6);
  objc_release(v6);
  objc_release(v5);
  if ( v7 )
  {
    v8 = objc_alloc(&OBJC_CLASS___DLWTLSBackend);
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "server"));
    v10 = -[DLWBackend initWithServer:delegate:](v8, "initWithServer:delegate:", v9, v7);
    objc_release(v9);
    -[DLWBackend setTlsWrap:](v10, "setTlsWrap:", 1);
    -[DLWChainBackend setBackend:](v7, "setBackend:", v10);
    -[DLWChainBackend setForward:](v7, "setForward:", v4);
    -[DLWBackend setTlsWrap:](v7, "setTlsWrap:", 1);
    objc_release(v10);
  }
  objc_release(v4);
  return v7;
}