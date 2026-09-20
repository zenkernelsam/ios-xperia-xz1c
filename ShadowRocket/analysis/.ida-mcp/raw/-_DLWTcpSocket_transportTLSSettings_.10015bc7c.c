// -[DLWTcpSocket transportTLSSettings] @ 0x10015bc7c
id __cdecl -[DLWTcpSocket transportTLSSettings](DLWTcpSocket *self, SEL a2)
{
  id v3; // x19
  void *v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket transportEventDelegate](self, "transportEventDelegate"));
  if ( (objc_opt_respondsToSelector(v3, "tlsSettingsForTcpSocket:") & 1) != 0 )
    v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "tlsSettingsForTcpSocket:", self));
  else
    v4 = 0;
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
