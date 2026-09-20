// -[DLWChainTransport dequeueReadIfNeeded] @ 0x10002c668
void __cdecl -[DLWChainTransport dequeueReadIfNeeded](DLWChainTransport *self, SEL a2)
{
  GCDAsyncReadPacket *v3; // x20
  NSMutableArray *v4; // x20
  void *v5; // x21
  void *v6; // x21

  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport currentRead](self, "currentRead"));
  if ( !v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport readQueue](self, "readQueue"));
    v5 = -[NSMutableArray count](v4, "count");
    objc_release(v4);
    if ( !v5 )
      return;
    v3 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport readQueue](self, "readQueue"));
    v6 = objc_retainAutoreleasedReturnValue(-[GCDAsyncReadPacket popObject](v3, "popObject"));
    -[DLWChainTransport setCurrentRead:](self, "setCurrentRead:", v6);
    objc_release(v6);
  }
  objc_release(v3);
}
