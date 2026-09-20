// -[DLWChainRelay decryptData:host:port:] @ 0x100051ac0
id __cdecl -[DLWChainRelay decryptData:host:port:](DLWChainRelay *self, SEL a2, id a3, id *a4, unsigned __int16 *a5)
{
  id v8; // x20
  DLWRelayProtocol *v9; // x23
  DLWRelayProtocol *v10; // x23
  void *v11; // x24
  DLWRelayProtocol *v12; // x23
  DLWRelayProtocol *v13; // x22
  void *v14; // x19

  v8 = objc_retain(a3);
  if ( objc_msgSend(v8, "length") )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWChainRelay forward](self, "forward"));
    objc_release(v9);
    if ( v9 )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWChainRelay forward](self, "forward"));
      v11 = objc_retainAutoreleasedReturnValue(-[DLWRelayProtocol decryptData:host:port:](v10, "decryptData:host:port:", v8, a4, a5));
      objc_release(v8);
      objc_release(v10);
      v8 = v11;
    }
  }
  if ( objc_msgSend(v8, "length") )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWChainRelay relay](self, "relay"));
    objc_release(v12);
    if ( v12 )
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWChainRelay relay](self, "relay"));
      v14 = objc_retainAutoreleasedReturnValue(-[DLWRelayProtocol decryptData:host:port:](v13, "decryptData:host:port:", v8, a4, a5));
      objc_release(v8);
      objc_release(v13);
      v8 = v14;
    }
  }
  return objc_autoreleaseReturnValue(v8);
}
