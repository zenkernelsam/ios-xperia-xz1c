// -[DLWTcpSocket quicSocketDidDisconnect:withError:] @ 0x100160e38
void __cdecl -[DLWTcpSocket quicSocketDidDisconnect:withError:](DLWTcpSocket *self, SEL a2, id a3, id a4)
{
  -[DLWTcpSocket notifyTransportDidDisconnectWithError:markDisconnected:](
    self,
    "notifyTransportDidDisconnectWithError:markDisconnected:",
    a4,
    1);
}
