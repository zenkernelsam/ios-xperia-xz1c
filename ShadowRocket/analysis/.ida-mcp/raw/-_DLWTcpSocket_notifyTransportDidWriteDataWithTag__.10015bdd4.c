// -[DLWTcpSocket notifyTransportDidWriteDataWithTag:] @ 0x10015bdd4
void __cdecl -[DLWTcpSocket notifyTransportDidWriteDataWithTag:](DLWTcpSocket *self, SEL a2, signed __int64 a3)
{
  id v5; // x20

  v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket transportEventDelegate](self, "transportEventDelegate"));
  if ( (objc_opt_respondsToSelector(v5, "tcpSocket:didWriteDataWithTag:") & 1) != 0 )
    objc_msgSend(v5, "tcpSocket:didWriteDataWithTag:", self, a3);
  objc_release(v5);
}
