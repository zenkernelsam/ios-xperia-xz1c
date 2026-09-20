// -[DLWBrookBackend backendTlsSettings] @ 0x1001abad4 size=0x5c
id __cdecl -[DLWBrookBackend backendTlsSettings](DLWBrookBackend *self, SEL a2)
{
  id v3; // x19
  DLWServer *v4; // x20

  if ( (-[DLWBackend flags](self, "flags") & 2) != 0 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v3 = objc_retainAutoreleasedReturnValue(-[DLWServer backendTlsSettings](v4, "backendTlsSettings"));
    objc_release(v4);
  }
  else
  {
    v3 = 0;
  }
  return objc_autoreleaseReturnValue(v3);
}