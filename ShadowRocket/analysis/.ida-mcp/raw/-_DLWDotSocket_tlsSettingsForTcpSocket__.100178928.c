// -[DLWDotSocket tlsSettingsForTcpSocket:] @ 0x100178928 size=0xe0
id __cdecl -[DLWDotSocket tlsSettingsForTcpSocket:](DLWDotSocket *self, SEL a2, id a3)
{
  DLWBackend *v4; // x20
  DLWBackend *v5; // x20
  char v6; // w21
  DLWBackend *v7; // x20
  id v8; // x19
  DLWDNSServer *v9; // x20
  unsigned __int8 v10; // w21

  v4 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend", a3));
  objc_release(v4);
  if ( !v4 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v10 = -[DLWDNSServer isTCP](v9, "isTCP");
    objc_release(v9);
    if ( (v10 & 1) == 0 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWDotSocket backendPreTlsSettings](self, "backendPreTlsSettings"));
      return objc_autoreleaseReturnValue(v8);
    }
    goto LABEL_5;
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
  v6 = objc_opt_respondsToSelector(v5, "backendTlsSettings");
  objc_release(v5);
  if ( (v6 & 1) == 0 )
  {
LABEL_5:
    v8 = 0;
    return objc_autoreleaseReturnValue(v8);
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendTlsSettings](v7, "backendTlsSettings"));
  objc_release(v7);
  return objc_autoreleaseReturnValue(v8);
}