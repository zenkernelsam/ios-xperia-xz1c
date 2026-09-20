// -[DLWSnellSession tlsSettingsForTcpSocket:] @ 0x10004c2f4 size=0x44
id __cdecl -[DLWSnellSession tlsSettingsForTcpSocket:](DLWSnellSession *self, SEL a2, id a3)
{
  DLWSnellBackend *v3; // x19
  id v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWSnellSession backend](self, "backend", a3));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWSnellBackend backendTlsSettings](v3, "backendTlsSettings"));
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}