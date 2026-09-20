// -[DLWChainBackend backendReadData:state:] @ 0x10010e604 size=0x110
id __cdecl -[DLWChainBackend backendReadData:state:](DLWChainBackend *self, SEL a2, id a3, signed __int64 *a4)
{
  id v6; // x19
  void *v7; // x22
  bool v8; // zf
  void *v9; // x20

  v6 = objc_retain(a3);
  if ( objc_msgSend(v6, "length") && (objc_opt_respondsToSelector(self->_forward, "backendReadData:state:") & 1) != 0 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendReadData:state:](self->_forward, "backendReadData:state:", v6, a4));
    objc_release(v6);
    v6 = v7;
  }
  v8 = *a4 != 4 && (*a4 & 2) == 0;
  if ( v8
    && objc_msgSend(v6, "length")
    && (self->handshaked.forawrd || -[DLWBackend tlsWrap](self, "tlsWrap"))
    && (objc_opt_respondsToSelector(self->_backend, "backendReadData:state:") & 1) != 0 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendReadData:state:](self->_backend, "backendReadData:state:", v6, a4));
    objc_release(v6);
    v6 = v9;
  }
  objc_release(objc_retainAutoreleaseReturnValue(v6));
  return v6;
}