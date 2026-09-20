// -[DLWMieruSession tcpSocket:didConnectToHost:port:] @ 0x1000a0588 size=0x30
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMieruSession tcpSocket:didConnectToHost:port:](
        DLWMieruSession *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  -[DLWMuxSession setConnected:](self, "setConnected:", 1, a4, a5);
  -[DLWMuxWindowSession notifyDidHandshake](self, "notifyDidHandshake");
  -[DLWMieruSession continueRead](self, "continueRead");
}