// -[DLWTailscaleTCPConnection tcpSocket:didConnectToHost:port:] @ 0x10013bff4
// local variable allocation has failed, the output may be wrong!
// attributes: thunk
void __cdecl -[DLWTailscaleTCPConnection tcpSocket:didConnectToHost:port:](
        DLWTailscaleTCPConnection *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  -[DLWTailscaleTCPConnection notifyReady](self, "notifyReady", a3, a4, a5);
}
