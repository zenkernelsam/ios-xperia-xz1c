// -[DLWTcpRelaySocket udpTransportReadData:state:] @ 0x1000b4ee4
id __cdecl -[DLWTcpRelaySocket udpTransportReadData:state:](DLWTcpRelaySocket *self, SEL a2, id a3, signed __int64 *a4)
{
  id v6; // x19
  DLWRelaySocket *v7; // x22
  DLWBackend *v8; // x0
  DLWBackend *v9; // x21
  DLWBackend *v10; // x23
  id v11; // x0
  void *v12; // x20

  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpRelaySocket](self, "udpRelaySocket"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
  v9 = v8;
  if ( v7 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWBackend backend](v8, "backend"));
    objc_release(v9);
    v9 = v10;
  }
  objc_release(v7);
  if ( (objc_opt_respondsToSelector(v9, "backendReadData:state:") & 1) != 0 )
    v11 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendReadData:state:](v9, "backendReadData:state:", v6, a4));
  else
    v11 = objc_retain(v6);
  v12 = v11;
  objc_release(v9);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v12);
}
