// -[DLWChainRelay encryptData:host:port:] @ 0x100051948
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWChainRelay encryptData:host:port:](DLWChainRelay *self, SEL a2, id a3, id a4, unsigned __int16 a5)
{
  __int64 v5; // x22
  id v8; // x20
  id v9; // x19
  DLWRelayProtocol *v10; // x23
  DLWRelayProtocol *v11; // x23
  void *v12; // x22
  DLWRelayProtocol *v13; // x22
  DLWRelayProtocol *v14; // x22
  DLWServer *v15; // x23
  id v16; // x24
  DLWServer *v17; // x21
  void *v18; // x25

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWChainRelay relay](self, "relay"));
  objc_release(v10);
  if ( v10 )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWChainRelay relay](self, "relay"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWRelayProtocol encryptData:host:port:](v11, "encryptData:host:port:", v8, v9, v5));
    objc_release(v8);
    objc_release(v11);
    v8 = v12;
  }
  v13 = objc_retainAutoreleasedReturnValue(-[DLWChainRelay forward](self, "forward"));
  objc_release(v13);
  if ( v13 )
  {
    v14 = objc_retainAutoreleasedReturnValue(-[DLWChainRelay forward](self, "forward"));
    v15 = objc_retainAutoreleasedReturnValue(-[DLWRelay server](self, "server"));
    v16 = objc_retainAutoreleasedReturnValue(-[DLWServer finalHost](v15, "finalHost"));
    v17 = objc_retainAutoreleasedReturnValue(-[DLWRelay server](self, "server"));
    v18 = objc_retainAutoreleasedReturnValue(
            -[DLWRelayProtocol encryptData:host:port:](
              v14,
              "encryptData:host:port:",
              v8,
              v16,
              -[DLWServer finalPort](v17, "finalPort")));
    objc_release(v8);
    objc_release(v17);
    objc_release(v16);
    objc_release(v15);
    objc_release(v14);
    v8 = v18;
  }
  objc_release(v9);
  return objc_autoreleaseReturnValue(v8);
}
