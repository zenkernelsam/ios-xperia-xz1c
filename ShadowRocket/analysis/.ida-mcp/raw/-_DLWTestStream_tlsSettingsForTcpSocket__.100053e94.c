// -[DLWTestStream tlsSettingsForTcpSocket:] @ 0x100053e94
id __cdecl -[DLWTestStream tlsSettingsForTcpSocket:](DLWTestStream *self, SEL a2, id a3)
{
  DLWBackend *v4; // x0
  DLWBackend *v5; // x20
  DLWBackend *v6; // x21
  char v7; // w22
  DLWBackend *v8; // x20
  void *v9; // x19

  v4 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend", a3));
  if ( v4
    && (v5 = v4,
        v6 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend")),
        v7 = objc_opt_respondsToSelector(v6, "backendTlsSettings"),
        objc_release(v6),
        objc_release(v5),
        (v7 & 1) != 0) )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendTlsSettings](v8, "backendTlsSettings"));
    objc_release(v8);
  }
  else
  {
    v9 = 0;
  }
  return objc_autoreleaseReturnValue(v9);
}
