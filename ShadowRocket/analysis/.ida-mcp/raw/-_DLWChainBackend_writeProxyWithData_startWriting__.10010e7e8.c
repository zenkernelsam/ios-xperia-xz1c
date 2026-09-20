// -[DLWChainBackend writeProxyWithData:startWriting:] @ 0x10010e7e8 size=0xa4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWChainBackend writeProxyWithData:startWriting:](DLWChainBackend *self, SEL a2, id a3, bool a4)
{
  _BOOL8 v4; // x19
  id v6; // x20
  DLWBackend *forward; // x0
  void *v8; // x22
  DLWBackendDelegate *v9; // x21

  v4 = a4;
  v6 = objc_retain(a3);
  forward = self->_forward;
  if ( forward && (objc_opt_respondsToSelector(forward, "backendWriteData:") & 1) != 0 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendWriteData:](self->_forward, "backendWriteData:", v6));
    objc_release(v6);
    v6 = v8;
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
  -[DLWBackendDelegate writeProxyWithData:startWriting:](v9, "writeProxyWithData:startWriting:", v6, v4);
  objc_release(v9);
  objc_release(v6);
}