// -[DLWProxyStream tlsSettingsForTcpSocket:] @ 0x1001956f4
id __cdecl -[DLWProxyStream tlsSettingsForTcpSocket:](DLWProxyStream *self, SEL a2, id a3)
{
  id v4; // x19
  DLWBackend *v5; // x0
  DLWBackend *v6; // x20
  DLWBackend *v7; // x21
  char v8; // w22
  DLWBackend *v9; // x20

  if ( (-[DLWBaseStream flags](self, "flags", a3) & 0x2000) != 0 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    if ( v5
      && (v6 = v5,
          v7 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend")),
          v8 = objc_opt_respondsToSelector(v7, "backendTlsSettings"),
          objc_release(v7),
          objc_release(v6),
          (v8 & 1) != 0) )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
      v4 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendTlsSettings](v9, "backendTlsSettings"));
      objc_release(v9);
    }
    else
    {
      v4 = 0;
    }
  }
  else
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream backendPreTlsSettings](self, "backendPreTlsSettings"));
  }
  return objc_autoreleaseReturnValue(v4);
}
