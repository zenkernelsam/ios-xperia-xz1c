// -[DLWTcpSocket notifyTransportDidReadData:withTag:] @ 0x10015bd5c
void __cdecl -[DLWTcpSocket notifyTransportDidReadData:withTag:](DLWTcpSocket *self, SEL a2, id a3, signed __int64 a4)
{
  id v6; // x19
  id v7; // x22

  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket transportEventDelegate](self, "transportEventDelegate"));
  if ( (objc_opt_respondsToSelector(v7, "tcpSocket:didReadData:withTag:") & 1) != 0 )
    objc_msgSend(v7, "tcpSocket:didReadData:withTag:", self, v6, a4);
  objc_release(v7);
  objc_release(v6);
}
