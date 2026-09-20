// -[DLWHTTP2UpstreamBase tlsSettingsForTcpSocket:] @ 0x1000812f8 size=0x78
id __cdecl -[DLWHTTP2UpstreamBase tlsSettingsForTcpSocket:](DLWHTTP2UpstreamBase *self, SEL a2, id a3)
{
  DLWBackend *v4; // x20
  DLWBackend *v5; // x20
  id v6; // x19

  v4 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend", a3));
  objc_release(v4);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendTlsSettings](v5, "backendTlsSettings"));
    objc_release(v5);
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backendPreTlsSettings](self, "backendPreTlsSettings"));
  }
  return objc_autoreleaseReturnValue(v6);
}