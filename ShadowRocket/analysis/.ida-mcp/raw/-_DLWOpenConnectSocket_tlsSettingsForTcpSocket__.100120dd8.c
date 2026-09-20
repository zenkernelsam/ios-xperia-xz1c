// -[DLWOpenConnectSocket tlsSettingsForTcpSocket:] @ 0x100120dd8
id __cdecl -[DLWOpenConnectSocket tlsSettingsForTcpSocket:](DLWOpenConnectSocket *self, SEL a2, id a3)
{
  DLWServer *v3; // x19
  id v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server", a3));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer backendTlsSettings](v3, "backendTlsSettings"));
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
