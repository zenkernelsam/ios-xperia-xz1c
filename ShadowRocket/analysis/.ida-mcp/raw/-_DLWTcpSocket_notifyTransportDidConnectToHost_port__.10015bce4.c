// -[DLWTcpSocket notifyTransportDidConnectToHost:port:] @ 0x10015bce4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWTcpSocket notifyTransportDidConnectToHost:port:](
        DLWTcpSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4)
{
  __int64 v4; // x20
  id v6; // x19
  id v7; // x22

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket transportEventDelegate](self, "transportEventDelegate"));
  if ( (objc_opt_respondsToSelector(v7, "tcpSocket:didConnectToHost:port:") & 1) != 0 )
    objc_msgSend(v7, "tcpSocket:didConnectToHost:port:", self, v6, v4);
  objc_release(v7);
  objc_release(v6);
}
