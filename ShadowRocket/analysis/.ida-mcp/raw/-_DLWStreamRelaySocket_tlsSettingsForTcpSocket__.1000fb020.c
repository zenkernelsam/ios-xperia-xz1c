// -[DLWStreamRelaySocket tlsSettingsForTcpSocket:] @ 0x1000fb020
id __cdecl -[DLWStreamRelaySocket tlsSettingsForTcpSocket:](DLWStreamRelaySocket *self, SEL a2, id a3)
{
  DLWBackend *v4; // x20
  char v5; // w21
  DLWBackend *v6; // x20
  void *v7; // x19

  v4 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend", a3));
  v5 = objc_opt_respondsToSelector(v4, "backendTlsSettings");
  objc_release(v4);
  if ( (v5 & 1) != 0 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendTlsSettings](v6, "backendTlsSettings"));
    objc_release(v6);
  }
  else
  {
    v7 = 0;
  }
  return objc_autoreleaseReturnValue(v7);
}
