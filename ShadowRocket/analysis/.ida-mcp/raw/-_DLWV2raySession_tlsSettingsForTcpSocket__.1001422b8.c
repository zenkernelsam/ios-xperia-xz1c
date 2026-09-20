// -[DLWV2raySession tlsSettingsForTcpSocket:] @ 0x1001422b8 size=0x88
id __cdecl -[DLWV2raySession tlsSettingsForTcpSocket:](DLWV2raySession *self, SEL a2, id a3)
{
  id v4; // x20
  char v5; // w21
  id v6; // x20
  void *v7; // x19

  v4 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend", a3));
  v5 = objc_opt_respondsToSelector(v4, "backendTlsSettings");
  objc_release(v4);
  if ( (v5 & 1) != 0 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession backend](self, "backend"));
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "backendTlsSettings"));
    objc_release(v6);
  }
  else
  {
    v7 = 0;
  }
  return objc_autoreleaseReturnValue(v7);
}