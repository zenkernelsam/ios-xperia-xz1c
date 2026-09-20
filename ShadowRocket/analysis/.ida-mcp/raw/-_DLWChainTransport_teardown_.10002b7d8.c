// -[DLWChainTransport teardown] @ 0x10002b7d8
void __cdecl -[DLWChainTransport teardown](DLWChainTransport *self, SEL a2)
{
  DLWBackend *v3; // x20
  NSMutableArray *v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
  -[DLWBackend setDelegate:](v3, "setDelegate:", 0);
  objc_release(v3);
  -[DLWChainTransport setBackend:](self, "setBackend:", 0);
  -[DLWChainTransport setServer:](self, "setServer:", 0);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport readQueue](self, "readQueue"));
  -[NSMutableArray removeAllObjects](v4, "removeAllObjects");
  objc_release(v4);
  -[DLWChainTransport setReadQueue:](self, "setReadQueue:", 0);
  -[DLWChainTransport setReadBuffer:](self, "setReadBuffer:", 0);
  -[DLWChainTransport setCurrentRead:](self, "setCurrentRead:", 0);
  -[DLWChainTransport setReading:](self, "setReading:", 0);
  -[DLWChainTransport setTransportHandshaked:](self, "setTransportHandshaked:", 0);
  -[DLWChainTransport setTlsStarted:](self, "setTlsStarted:", 0);
  -[DLWChainTransport setDidNotifyConnect:](self, "setDidNotifyConnect:", 0);
  -[DLWChainTransport setTargetTLSSettings:](self, "setTargetTLSSettings:", 0);
  -[DLWChainTransport setActive:](self, "setActive:", 0);
  -[DLWChainTransport setChainSocket:](self, "setChainSocket:", 0);
}
