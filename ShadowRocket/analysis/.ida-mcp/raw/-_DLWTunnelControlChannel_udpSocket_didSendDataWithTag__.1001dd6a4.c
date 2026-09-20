// -[DLWTunnelControlChannel udpSocket:didSendDataWithTag:] @ 0x1001dd6a4 size=0xc
void __cdecl -[DLWTunnelControlChannel udpSocket:didSendDataWithTag:](
        DLWTunnelControlChannel *self,
        SEL a2,
        id a3,
        signed __int64 a4)
{
  objc_msgSend(a3, "receiveOnce:", 0, a4);
}