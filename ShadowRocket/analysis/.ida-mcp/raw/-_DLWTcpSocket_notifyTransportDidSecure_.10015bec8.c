// -[DLWTcpSocket notifyTransportDidSecure] @ 0x10015bec8
void __cdecl -[DLWTcpSocket notifyTransportDidSecure](DLWTcpSocket *self, SEL a2)
{
  id v3; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket transportEventDelegate](self, "transportEventDelegate"));
  if ( (objc_opt_respondsToSelector(v3, "tcpSocketDidSecure:") & 1) != 0 )
    objc_msgSend(v3, "tcpSocketDidSecure:", self);
  objc_release(v3);
}
