// -[DLWChainBackend backendConnectWithHost:onPort:isConnect:] @ 0x10010e39c size=0x120
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWChainBackend backendConnectWithHost:onPort:isConnect:](
        DLWChainBackend *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        bool a5)
{
  _BOOL8 v5; // x20
  void *v6; // x21
  id v8; // x19
  id v9; // x23
  DLWServer *v10; // x24
  void *v11; // x24
  DLWServer *v12; // x25
  unsigned __int8 v13; // w20

  v5 = a5;
  v6 = (void *)a4;
  v8 = objc_retain(a3);
  if ( -[DLWBackend tlsWrap](self->_backend, "tlsWrap") )
  {
    v9 = objc_retain(v8);
  }
  else
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWServer finalHost](v10, "finalHost"));
    objc_release(v10);
  }
  v11 = v6;
  if ( !-[DLWBackend tlsWrap](self->_backend, "tlsWrap") )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v11 = (void *)-[DLWServer finalPort](v12, "finalPort");
    objc_release(v12);
  }
  if ( (unsigned int)-[DLWBackend backendConnectWithHost:onPort:isConnect:](
                       self->_forward,
                       "backendConnectWithHost:onPort:isConnect:",
                       v9,
                       v11,
                       v5) )
    v13 = (unsigned __int8)-[DLWBackend backendConnectWithHost:onPort:isConnect:](
                             self->_backend,
                             "backendConnectWithHost:onPort:isConnect:",
                             v8,
                             v6,
                             v5);
  else
    v13 = 0;
  objc_release(v9);
  objc_release(v8);
  return v13;
}