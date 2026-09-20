// -[DLWTailscaleTCPConnection tcpSocketDidSecure:] @ 0x10013bff8
// attributes: thunk
void __cdecl -[DLWTailscaleTCPConnection tcpSocketDidSecure:](DLWTailscaleTCPConnection *self, SEL a2, id a3)
{
  -[DLWTailscaleTCPConnection notifyReady](self, "notifyReady", a3);
}
