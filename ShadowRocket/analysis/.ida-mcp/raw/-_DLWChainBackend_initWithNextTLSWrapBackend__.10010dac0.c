// -[DLWChainBackend initWithNextTLSWrapBackend:] @ 0x10010dac0 size=0x134
DLWChainBackend *__cdecl -[DLWChainBackend initWithNextTLSWrapBackend:](DLWChainBackend *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x21
  void *v6; // x22
  DLWChainBackend *v7; // x20
  DLWTLSBackend *v8; // x21
  void *v9; // x22
  void *v10; // x23
  DLWTLSBackend *v11; // x21
  objc_super v13; // [xsp+0h] [xbp-40h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "server"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "delegate"));
  v13.receiver = self;
  v13.super_class = (Class)&OBJC_CLASS___DLWChainBackend;
  v7 = -[DLWBackend initWithServer:delegate:](&v13, "initWithServer:delegate:", v5, v6);
  objc_release(v6);
  objc_release(v5);
  if ( v7 )
  {
    v8 = objc_alloc(&OBJC_CLASS___DLWTLSBackend);
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "server"));
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "delegate"));
    v11 = -[DLWBackend initWithServer:delegate:](v8, "initWithServer:delegate:", v9, v10);
    objc_release(v10);
    objc_release(v9);
    objc_msgSend(v4, "setDelegate:", v7);
    -[DLWChainBackend setBackend:](v7, "setBackend:", v4);
    -[DLWChainBackend setForward:](v7, "setForward:", v11);
    objc_release(v11);
  }
  objc_release(v4);
  return v7;
}