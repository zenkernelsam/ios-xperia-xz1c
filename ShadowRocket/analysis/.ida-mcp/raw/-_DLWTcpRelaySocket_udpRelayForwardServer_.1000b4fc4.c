// -[DLWTcpRelaySocket udpRelayForwardServer] @ 0x1000b4fc4
id __cdecl -[DLWTcpRelaySocket udpRelayForwardServer](DLWTcpRelaySocket *self, SEL a2)
{
  DLWBackend *v3; // x20
  __int64 v4; // x0
  char isKindOfClass; // w21
  DLWBackend *v6; // x20
  void *v7; // x21
  void *v8; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
  v4 = objc_opt_class(&OBJC_CLASS___DLWChainBackend);
  isKindOfClass = objc_opt_isKindOfClass(v3, v4);
  objc_release(v3);
  if ( (isKindOfClass & 1) != 0 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend forward](v6, "forward"));
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "server"));
    objc_release(v7);
    objc_release(v6);
  }
  else
  {
    v8 = 0;
  }
  return objc_autoreleaseReturnValue(v8);
}
