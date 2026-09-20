// -[DLWMuxSocket maybeDequeueRead] @ 0x10004f708
void __cdecl -[DLWMuxSocket maybeDequeueRead](DLWMuxSocket *self, SEL a2)
{
  GCDAsyncReadPacket *v3; // x0
  GCDAsyncReadPacket *currentRead; // x8
  unsigned int flags; // w8

  if ( !self->currentRead && (self->flags & 2) != 0 )
  {
    if ( -[NSMutableArray count](self->readQueue, "count") )
    {
      v3 = (GCDAsyncReadPacket *)objc_retainAutoreleasedReturnValue(-[NSMutableArray popObject](self->readQueue, "popObject"));
      currentRead = self->currentRead;
      self->currentRead = v3;
      objc_release(currentRead);
      -[DLWMuxSocket setupReadTimerWithTimeout:](self, "setupReadTimerWithTimeout:", self->currentRead->timeout);
      if ( (self->config & 1) != 0 && -[DLWServer supportsDatagram](self->server, "supportsDatagram") )
        -[DLWMuxSocket doReadDatagram:](self, "doReadDatagram:", 0);
      else
        -[DLWMuxSocket doReadData:](self, "doReadData:", 0);
    }
    else
    {
      flags = self->flags;
      if ( (flags & 0x20) != 0
        && ((flags & 0x40) == 0 || !-[NSMutableArray count](self->writeQueue, "count") && !self->currentWrite) )
      {
        -[DLWMuxSocket closeWithError:](self, "closeWithError:", 0);
      }
    }
  }
}
