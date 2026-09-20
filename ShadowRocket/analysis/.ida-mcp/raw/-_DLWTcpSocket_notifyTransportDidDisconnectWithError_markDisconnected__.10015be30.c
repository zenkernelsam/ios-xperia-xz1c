// -[DLWTcpSocket notifyTransportDidDisconnectWithError:markDisconnected:] @ 0x10015be30
void __cdecl -[DLWTcpSocket notifyTransportDidDisconnectWithError:markDisconnected:](
        DLWTcpSocket *self,
        SEL a2,
        id a3,
        bool a4)
{
  _BOOL4 v4; // w21
  id v6; // x19
  id v7; // x21

  v4 = a4;
  v6 = objc_retain(a3);
  if ( v4 )
  {
    self->nw_flags |= 4u;
    -[DLWTcpSocket tcp_closeWithError:](self, "tcp_closeWithError:", v6);
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket transportEventDelegate](self, "transportEventDelegate"));
  if ( (objc_opt_respondsToSelector(v7, "tcpSocketDidDisconnect:withError:") & 1) != 0 )
    objc_msgSend(v7, "tcpSocketDidDisconnect:withError:", self, v6);
  -[DLWTcpSocket finishDisconnectForFinalReleaseIfNeeded](self, "finishDisconnectForFinalReleaseIfNeeded");
  objc_release(v7);
  objc_release(v6);
}
