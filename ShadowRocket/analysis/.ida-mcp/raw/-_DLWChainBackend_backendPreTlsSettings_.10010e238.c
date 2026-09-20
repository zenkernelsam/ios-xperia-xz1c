// -[DLWChainBackend backendPreTlsSettings] @ 0x10010e238 size=0xa8
id __cdecl -[DLWChainBackend backendPreTlsSettings](DLWChainBackend *self, SEL a2)
{
  DLWBackendDelegate *v3; // x0
  DLWBackendDelegate *v4; // x20
  DLWBackendDelegate *v5; // x21
  char v6; // w22
  DLWBackendDelegate *v7; // x20
  void *v8; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
  if ( v3
    && (v4 = v3,
        v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate")),
        v6 = objc_opt_respondsToSelector(),
        objc_release(v5),
        objc_release(v4),
        (v6 & 1) != 0) )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWBackendDelegate backendPreTlsSettings](v7, "backendPreTlsSettings"));
    objc_release(v7);
  }
  else
  {
    v8 = 0;
  }
  return objc_autoreleaseReturnValue(v8);
}