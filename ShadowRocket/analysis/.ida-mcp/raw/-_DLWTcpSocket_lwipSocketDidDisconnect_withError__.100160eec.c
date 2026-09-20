// -[DLWTcpSocket lwipSocketDidDisconnect:withError:] @ 0x100160eec
void __cdecl -[DLWTcpSocket lwipSocketDidDisconnect:withError:](DLWTcpSocket *self, SEL a2, id a3, id a4)
{
  id v5; // x20

  self->nw_flags |= 4u;
  v5 = objc_retain(a4);
  -[DLWTcpSocket tcp_closeWithError:](self, "tcp_closeWithError:", v5);
  -[DLWTcpSocket notifyTransportDidDisconnectWithError:markDisconnected:](
    self,
    "notifyTransportDidDisconnectWithError:markDisconnected:",
    v5,
    0);
  objc_release(v5);
}
