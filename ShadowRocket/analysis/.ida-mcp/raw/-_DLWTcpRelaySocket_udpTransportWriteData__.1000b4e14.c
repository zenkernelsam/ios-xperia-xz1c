// -[DLWTcpRelaySocket udpTransportWriteData:] @ 0x1000b4e14
id __cdecl -[DLWTcpRelaySocket udpTransportWriteData:](DLWTcpRelaySocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWRelaySocket *v5; // x21
  DLWBackend *v6; // x0
  DLWBackend *v7; // x20
  DLWBackend *v8; // x22
  id v9; // x0
  void *v10; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpRelaySocket](self, "udpRelaySocket"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
  v7 = v6;
  if ( v5 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend backend](v6, "backend"));
    objc_release(v7);
    v7 = v8;
  }
  objc_release(v5);
  if ( (objc_opt_respondsToSelector(v7, "backendWriteData:") & 1) != 0 )
    v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendWriteData:](v7, "backendWriteData:", v4));
  else
    v9 = objc_retain(v4);
  v10 = v9;
  objc_release(v7);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v10);
}
