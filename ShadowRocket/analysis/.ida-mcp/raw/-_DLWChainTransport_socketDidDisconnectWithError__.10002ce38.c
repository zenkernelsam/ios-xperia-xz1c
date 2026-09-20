// -[DLWChainTransport socketDidDisconnectWithError:] @ 0x10002ce38 size=0x98
void __cdecl -[DLWChainTransport socketDidDisconnectWithError:](DLWChainTransport *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x20
  id v6; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport socketDelegate](self, "socketDelegate"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport callbackTcpSocket](self, "callbackTcpSocket"));
  -[DLWChainTransport teardown](self, "teardown");
  if ( (objc_opt_respondsToSelector(v5, "tcpSocketDidDisconnect:withError:") & 1) != 0 )
    objc_msgSend(v5, "tcpSocketDidDisconnect:withError:", v6, v4);
  objc_release(v6);
  objc_release(v5);
  objc_release(v4);
}