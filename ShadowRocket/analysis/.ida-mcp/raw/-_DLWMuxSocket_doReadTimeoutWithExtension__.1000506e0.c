// -[DLWMuxSocket doReadTimeoutWithExtension:] @ 0x1000506e0
void __cdecl -[DLWMuxSocket doReadTimeoutWithExtension:](DLWMuxSocket *self, SEL a2, double a3)
{
  GCDAsyncReadPacket *currentRead; // x8
  dispatch_time_t v5; // x0
  id v6; // x20

  currentRead = self->currentRead;
  if ( currentRead )
  {
    if ( a3 <= 0.0 )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSocket readTimeoutError](self, "readTimeoutError"));
      -[DLWMuxSocket closeWithError:](self, "closeWithError:", v6);
      objc_release(v6);
    }
    else
    {
      currentRead->timeout = currentRead->timeout + a3;
      v5 = dispatch_time(0, (__int64)(a3 * 1000000000.0));
      dispatch_source_set_timer((dispatch_source_t)self->readTimer, v5, 0xFFFFFFFFFFFFFFFFLL, 0x5F5E100u);
      self->flags &= ~8u;
      if ( (self->config & 1) != 0 && -[DLWServer supportsDatagram](self->server, "supportsDatagram") )
        -[DLWMuxSocket doReadDatagram:](self, "doReadDatagram:", 0);
      else
        -[DLWMuxSocket doReadData:](self, "doReadData:", 0);
    }
  }
}
