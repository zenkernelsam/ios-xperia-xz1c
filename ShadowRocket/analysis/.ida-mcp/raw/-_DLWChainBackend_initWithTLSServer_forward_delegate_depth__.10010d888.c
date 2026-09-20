// -[DLWChainBackend initWithTLSServer:forward:delegate:depth:] @ 0x10010d888 size=0x114
DLWChainBackend *__cdecl -[DLWChainBackend initWithTLSServer:forward:delegate:depth:](
        DLWChainBackend *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        signed __int64 a6)
{
  id v10; // x19
  id v11; // x20
  id v12; // x22
  DLWChainBackend *v13; // x23
  DLWTLSBackend *v14; // x24
  DLWBackend *v15; // x21
  objc_super v17; // [xsp+0h] [xbp-40h] BYREF

  v10 = objc_retain(a3);
  v11 = objc_retain(a4);
  v12 = objc_retain(a5);
  v17.receiver = self;
  v17.super_class = (Class)&OBJC_CLASS___DLWChainBackend;
  v13 = -[DLWBackend initWithServer:delegate:](&v17, "initWithServer:delegate:", v10, v12);
  if ( v13 )
  {
    v14 = -[DLWBackend initWithServer:delegate:](
            objc_alloc(&OBJC_CLASS___DLWTLSBackend),
            "initWithServer:delegate:",
            v10,
            v13);
    -[DLWChainBackend setBackend:](v13, "setBackend:", v14);
    objc_release(v14);
    v15 = objc_retainAutoreleasedReturnValue(
            +[DLWBackend backendWithServer:delegate:depth:](
              &OBJC_CLASS___DLWBackend,
              "backendWithServer:delegate:depth:",
              v11,
              v12,
              a6 + 1));
    -[DLWChainBackend setForward:](v13, "setForward:", v15);
    objc_release(v15);
  }
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
  return v13;
}