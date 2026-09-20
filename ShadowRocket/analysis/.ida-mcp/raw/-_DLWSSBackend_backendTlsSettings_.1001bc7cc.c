// -[DLWSSBackend backendTlsSettings] @ 0x1001bc7cc size=0x8c
id __cdecl -[DLWSSBackend backendTlsSettings](DLWSSBackend *self, SEL a2)
{
  DLWServer *v3; // x20
  unsigned int v4; // w21
  DLWServer *v5; // x20
  id v6; // x19

  if ( (-[DLWBackend flags](self, "flags") & 0x80) != 0
    || (v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server")),
        v4 = -[DLWServer supportsBackendTLS](v3, "supportsBackendTLS"),
        objc_release(v3),
        v4) )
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