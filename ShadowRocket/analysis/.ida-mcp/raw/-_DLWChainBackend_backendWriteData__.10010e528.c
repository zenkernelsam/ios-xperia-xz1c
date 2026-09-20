// -[DLWChainBackend backendWriteData:] @ 0x10010e528 size=0xdc
id __cdecl -[DLWChainBackend backendWriteData:](DLWChainBackend *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x22
  void *v6; // x20

  v4 = objc_retain(a3);
  if ( (self->handshaked.forawrd || -[DLWBackend tlsWrap](self, "tlsWrap"))
    && (objc_opt_respondsToSelector(self->_backend, "backendWriteData:") & 1) != 0 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendWriteData:](self->_backend, "backendWriteData:", v4));
    objc_release(v4);
    v4 = v5;
  }
  if ( (objc_opt_respondsToSelector(self->_forward, "backendWriteData:") & 1) != 0 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendWriteData:](self->_forward, "backendWriteData:", v4));
    objc_release(v4);
    v4 = v6;
  }
  return objc_autoreleaseReturnValue(v4);
}