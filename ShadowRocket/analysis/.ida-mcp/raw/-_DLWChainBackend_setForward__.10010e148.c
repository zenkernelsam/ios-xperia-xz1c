// -[DLWChainBackend setForward:] @ 0x10010e148 size=0x80
void __cdecl -[DLWChainBackend setForward:](DLWChainBackend *self, SEL a2, id a3)
{
  id v5; // x19
  DLWBackendDelegate *v6; // x21

  objc_storeStrong((id *)&self->_forward, a3);
  v5 = objc_retain(a3);
  -[DLWBackend setChain:](self->_forward, "setChain:", self);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
  -[DLWBackend setDelegate:](self->_forward, "setDelegate:", v6);
  objc_release(v5);
  objc_release(v6);
}