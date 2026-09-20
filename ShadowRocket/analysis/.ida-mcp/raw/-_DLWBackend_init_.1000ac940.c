// -[DLWBackend init] @ 0x1000ac940 size=0x64
DLWBackend *__cdecl -[DLWBackend init](DLWBackend *self, SEL a2)
{
  __int64 v2; // x1
  DLWBackend *v3; // x19
  __int64 v4; // x0
  DLWBackendAddress *endpoint; // x8
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWBackend;
  v3 = -[DLWBackend init](&v7, "init");
  if ( v3 )
  {
    v4 = objc_opt_new(&OBJC_CLASS___DLWBackendAddress, v2);
    endpoint = v3->_endpoint;
    v3->_endpoint = (DLWBackendAddress *)v4;
    objc_release(endpoint);
  }
  return v3;
}