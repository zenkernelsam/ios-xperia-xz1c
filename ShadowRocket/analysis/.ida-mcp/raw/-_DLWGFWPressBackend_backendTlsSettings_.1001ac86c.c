// -[DLWGFWPressBackend backendTlsSettings] @ 0x1001ac86c size=0x80
id __cdecl -[DLWGFWPressBackend backendTlsSettings](DLWGFWPressBackend *self, SEL a2)
{
  DLWServer *v3; // x20
  unsigned int v4; // w21
  DLWServer *v5; // x20
  id v6; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v4 = -[DLWServer supportsBackendTLS](v3, "supportsBackendTLS");
  objc_release(v3);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWServer backendTlsSettings](v5, "backendTlsSettings"));
    objc_release(v5);
  }
  else
  {
    v6 = 0;
  }
  return objc_autoreleaseReturnValue(v6);
}