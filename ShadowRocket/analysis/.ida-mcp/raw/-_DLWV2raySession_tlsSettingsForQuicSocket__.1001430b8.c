// -[DLWV2raySession tlsSettingsForQuicSocket:] @ 0x1001430b8 size=0x44
id __cdecl -[DLWV2raySession tlsSettingsForQuicSocket:](DLWV2raySession *self, SEL a2, id a3)
{
  DLWServer *v3; // x19
  id v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server", a3));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer backendTlsSettings](v3, "backendTlsSettings"));
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}