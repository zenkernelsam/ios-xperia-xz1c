// -[DLWWSBackend backendTlsSettings] @ 0x1000abe60 size=0x5c
id __cdecl -[DLWWSBackend backendTlsSettings](DLWWSBackend *self, SEL a2)
{
  DLWServer *v3; // x20
  id v4; // x19

  if ( -[DLWWSBackend usingTLS](self, "usingTLS") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWServer backendPluginTlsSettings](v3, "backendPluginTlsSettings"));
    objc_release(v3);
  }
  else
  {
    v4 = 0;
  }
  return objc_autoreleaseReturnValue(v4);
}