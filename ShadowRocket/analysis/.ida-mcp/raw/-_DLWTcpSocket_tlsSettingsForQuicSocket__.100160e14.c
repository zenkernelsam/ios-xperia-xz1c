// -[DLWTcpSocket tlsSettingsForQuicSocket:] @ 0x100160e14
// attributes: thunk
id __cdecl -[DLWTcpSocket tlsSettingsForQuicSocket:](DLWTcpSocket *self, SEL a2, id a3)
{
  return -[DLWTcpSocket transportTLSSettings](self, "transportTLSSettings", a3);
}
