// -[DLWChainBackend backendTlsSettings] @ 0x10010e2e0 size=0x50
id __cdecl -[DLWChainBackend backendTlsSettings](DLWChainBackend *self, SEL a2)
{
  void *v3; // x0

  if ( (objc_opt_respondsToSelector(self->_forward, "backendTlsSettings") & 1) != 0 )
    v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendTlsSettings](self->_forward, "backendTlsSettings"));
  else
    v3 = 0;
  return objc_autoreleaseReturnValue(v3);
}