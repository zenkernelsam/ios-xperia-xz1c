// -[DLWTcpSocket tlsSettingsForLwipSocket:] @ 0x100160ec4
// attributes: thunk
id __cdecl -[DLWTcpSocket tlsSettingsForLwipSocket:](DLWTcpSocket *self, SEL a2, id a3)
{
  return -[DLWTcpSocket transportTLSSettings](self, "transportTLSSettings", a3);
}
