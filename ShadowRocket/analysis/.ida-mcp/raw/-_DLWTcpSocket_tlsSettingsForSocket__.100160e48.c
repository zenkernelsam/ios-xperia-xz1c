// -[DLWTcpSocket tlsSettingsForSocket:] @ 0x100160e48
// attributes: thunk
id __cdecl -[DLWTcpSocket tlsSettingsForSocket:](DLWTcpSocket *self, SEL a2, id a3)
{
  return -[DLWTcpSocket transportTLSSettings](self, "transportTLSSettings", a3);
}
