// -[DLWTcpSocket muxSocketDidDisconnect:withError:] @ 0x10016152c
void __cdecl -[DLWTcpSocket muxSocketDidDisconnect:withError:](DLWTcpSocket *self, SEL a2, id a3, id a4)
{
  -[DLWTcpSocket notifyTransportDidDisconnectWithError:markDisconnected:](
    self,
    "notifyTransportDidDisconnectWithError:markDisconnected:",
    a4,
    1);
}
