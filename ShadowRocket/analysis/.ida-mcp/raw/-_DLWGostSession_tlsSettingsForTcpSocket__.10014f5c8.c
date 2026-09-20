// -[DLWGostSession tlsSettingsForTcpSocket:] @ 0x10014f5c8 size=0x8c
id __cdecl -[DLWGostSession tlsSettingsForTcpSocket:](DLWGostSession *self, SEL a2, id a3)
{
  DLWServer *v4; // x19
  id v5; // x0
  void *v6; // x20

  if ( -[DLWGostSession usingTrojan](self, "usingTrojan", a3) )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServer backendTlsSettings](v4, "backendTlsSettings"));
  }
  else
  {
    if ( !-[DLWGostSession usingTLS](self, "usingTLS") )
    {
      v6 = 0;
      return objc_autoreleaseReturnValue(v6);
    }
    v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServer backendPluginTlsSettings](v4, "backendPluginTlsSettings"));
  }
  v6 = v5;
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}