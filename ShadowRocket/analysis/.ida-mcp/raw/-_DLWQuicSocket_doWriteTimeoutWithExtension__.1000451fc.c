// -[DLWQuicSocket doWriteTimeoutWithExtension:] @ 0x1000451fc
void __cdecl -[DLWQuicSocket doWriteTimeoutWithExtension:](DLWQuicSocket *self, SEL a2, double a3)
{
  GCDAsyncWritePacket *currentWrite; // x8
  dispatch_time_t v5; // x0
  id v6; // x20

  currentWrite = self->currentWrite;
  if ( currentWrite )
  {
    if ( a3 <= 0.0 )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWQuicSocket writeTimeoutError](self, "writeTimeoutError"));
      -[DLWQuicSocket closeWithError:](self, "closeWithError:", v6);
      objc_release(v6);
    }
    else
    {
      currentWrite->timeout = currentWrite->timeout + a3;
      v5 = dispatch_time(0, (__int64)(a3 * 1000000000.0));
      dispatch_source_set_timer((dispatch_source_t)self->writeTimer, v5, 0xFFFFFFFFFFFFFFFFLL, 0x5F5E100u);
      self->flags &= ~0x10u;
      -[DLWQuicSocket doWriteData](self, "doWriteData");
    }
  }
}
