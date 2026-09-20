// -[DLWChainTransport notifyDidConnectIfReady] @ 0x10002bd28
void __cdecl -[DLWChainTransport notifyDidConnectIfReady](DLWChainTransport *self, SEL a2)
{
  id v3; // x20
  id v4; // x21
  NSString *v5; // x22

  if ( !-[DLWChainTransport didNotifyConnect](self, "didNotifyConnect")
    && -[DLWChainTransport transportHandshaked](self, "transportHandshaked")
    && -[DLWChainTransport startTLSIfNeeded](self, "startTLSIfNeeded") )
  {
    -[DLWChainTransport setDidNotifyConnect:](self, "setDidNotifyConnect:", 1);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport socketDelegate](self, "socketDelegate"));
    if ( (objc_opt_respondsToSelector(v3, "tcpSocket:didConnectToHost:port:") & 1) != 0 )
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport callbackTcpSocket](self, "callbackTcpSocket"));
      v5 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport remoteHost](self, "remoteHost"));
      objc_msgSend(v3, "tcpSocket:didConnectToHost:port:", v4, v5, -[DLWChainTransport remotePort](self, "remotePort"));
      objc_release(v5);
      objc_release(v4);
    }
    objc_release(v3);
  }
}
