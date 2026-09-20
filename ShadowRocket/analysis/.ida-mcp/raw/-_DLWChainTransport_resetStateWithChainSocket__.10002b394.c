// -[DLWChainTransport resetStateWithChainSocket:] @ 0x10002b394 size=0xd0
void __cdecl -[DLWChainTransport resetStateWithChainSocket:](DLWChainTransport *self, SEL a2, id a3)
{
  id v4; // x20
  GCDAsyncSocketPreBuffer *v5; // x20
  __int64 v6; // x1
  void *v7; // x20

  v4 = objc_retain(a3);
  -[DLWChainTransport setActive:](self, "setActive:", 0);
  -[DLWChainTransport setChainSocket:](self, "setChainSocket:", v4);
  objc_release(v4);
  -[DLWChainTransport setReading:](self, "setReading:", 0);
  -[DLWChainTransport setTransportHandshaked:](self, "setTransportHandshaked:", 0);
  -[DLWChainTransport setTlsStarted:](self, "setTlsStarted:", 0);
  -[DLWChainTransport setDidNotifyConnect:](self, "setDidNotifyConnect:", 0);
  v5 = -[GCDAsyncSocketPreBuffer initWithCapacity:](
         objc_alloc(&OBJC_CLASS___GCDAsyncSocketPreBuffer),
         "initWithCapacity:",
         4096);
  -[DLWChainTransport setReadBuffer:](self, "setReadBuffer:", v5);
  objc_release(v5);
  v7 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v6);
  -[DLWChainTransport setReadQueue:](self, "setReadQueue:", v7);
  objc_release(v7);
  -[DLWChainTransport setCurrentRead:](self, "setCurrentRead:", 0);
}