// -[DLWQuicSocket maybeDequeueRead] @ 0x100043db8
void __cdecl -[DLWQuicSocket maybeDequeueRead](DLWQuicSocket *self, SEL a2)
{
  GCDAsyncReadPacket *v3; // x0
  GCDAsyncReadPacket *currentRead; // x8
  GCDAsyncReadPacket *v5; // x20
  __int64 v6; // x0
  unsigned int flags; // w8

  if ( !self->currentRead && (self->flags & 2) != 0 )
  {
    if ( -[NSMutableArray count](self->readQueue, "count") )
    {
      v3 = (GCDAsyncReadPacket *)objc_retainAutoreleasedReturnValue(-[NSMutableArray popObject](self->readQueue, "popObject"));
      currentRead = self->currentRead;
      self->currentRead = v3;
      objc_release(currentRead);
      v5 = self->currentRead;
      v6 = objc_opt_class(&OBJC_CLASS___GCDAsyncSpecialPacket);
      if ( (objc_opt_isKindOfClass(v5, v6) & 1) != 0 )
      {
        self->flags |= 0x800u;
        -[DLWQuicSocket maybeStartTLS](self, "maybeStartTLS");
      }
      else
      {
        -[DLWQuicSocket setupReadTimerWithTimeout:](self, "setupReadTimerWithTimeout:", self->currentRead->timeout);
        -[DLWQuicSocket doReadData](self, "doReadData");
      }
    }
    else
    {
      flags = self->flags;
      if ( (flags & 0x20) != 0 )
      {
        if ( (flags & 0x40) == 0 || !-[NSMutableArray count](self->writeQueue, "count") && !self->currentWrite )
          -[DLWQuicSocket closeWithError:](self, "closeWithError:", 0);
      }
      else if ( !-[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes") )
      {
        -[DLWQuicSocket resumeReadSource](self, "resumeReadSource");
      }
    }
  }
}
