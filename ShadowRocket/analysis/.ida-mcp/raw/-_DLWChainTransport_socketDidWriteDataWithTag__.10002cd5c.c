// -[DLWChainTransport socketDidWriteDataWithTag:] @ 0x10002cd5c size=0x88
void __cdecl -[DLWChainTransport socketDidWriteDataWithTag:](DLWChainTransport *self, SEL a2, signed __int64 a3)
{
  id v5; // x20
  id v6; // x21

  if ( a3 != 0x8000000000000000LL )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport socketDelegate](self, "socketDelegate"));
    if ( (objc_opt_respondsToSelector(v5, "tcpSocket:didWriteDataWithTag:") & 1) != 0 )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport callbackTcpSocket](self, "callbackTcpSocket"));
      objc_msgSend(v5, "tcpSocket:didWriteDataWithTag:", v6, a3);
      objc_release(v6);
    }
    objc_release(v5);
  }
}