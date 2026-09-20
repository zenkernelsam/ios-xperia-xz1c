// -[DLWHTTP2Session tlsSettingsForTcpSocket:] @ 0x1000ff55c size=0x88
id __cdecl -[DLWHTTP2Session tlsSettingsForTcpSocket:](DLWHTTP2Session *self, SEL a2, id a3)
{
  DLWServer *v4; // x20
  unsigned int v5; // w21
  DLWServer *v6; // x0
  DLWServer *v7; // x19
  id v8; // x0
  void *v9; // x20

  v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server", a3));
  v5 = -[DLWServer supportsPlugin](v4, "supportsPlugin");
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v7 = v6;
  if ( v5 )
    v8 = objc_retainAutoreleasedReturnValue(-[DLWServer backendPluginTlsSettings](v6, "backendPluginTlsSettings"));
  else
    v8 = objc_retainAutoreleasedReturnValue(-[DLWServer backendTlsSettings](v6, "backendTlsSettings"));
  v9 = v8;
  objc_release(v7);
  return objc_autoreleaseReturnValue(v9);
}