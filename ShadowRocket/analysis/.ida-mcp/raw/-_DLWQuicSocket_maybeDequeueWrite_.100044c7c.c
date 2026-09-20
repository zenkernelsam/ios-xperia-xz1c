// -[DLWQuicSocket maybeDequeueWrite] @ 0x100044c7c
void __cdecl -[DLWQuicSocket maybeDequeueWrite](DLWQuicSocket *self, SEL a2)
{
  GCDAsyncWritePacket *v3; // x0
  GCDAsyncWritePacket *currentWrite; // x8
  GCDAsyncWritePacket *v5; // x20
  __int64 v6; // x0
  unsigned int flags; // w8

  if ( !self->currentWrite && (self->flags & 2) != 0 )
  {
    if ( -[NSMutableArray count](self->writeQueue, "count") )
    {
      v3 = (GCDAsyncWritePacket *)objc_retainAutoreleasedReturnValue(-[NSMutableArray popObject](self->writeQueue, "popObject"));
      currentWrite = self->currentWrite;
      self->currentWrite = v3;
      objc_release(currentWrite);
      v5 = self->currentWrite;
      v6 = objc_opt_class(&OBJC_CLASS___GCDAsyncSpecialPacket);
      if ( (objc_opt_isKindOfClass(v5, v6) & 1) != 0 )
      {
        self->flags |= 0x1000u;
        -[DLWQuicSocket maybeStartTLS](self, "maybeStartTLS");
      }
      else
      {
        -[DLWQuicSocket setupWriteTimerWithTimeout:](self, "setupWriteTimerWithTimeout:", self->currentWrite->timeout);
        -[DLWQuicSocket doWriteData](self, "doWriteData");
      }
    }
    else
    {
      flags = self->flags;
      if ( (flags & 0x40) != 0
        && ((flags & 0x20) == 0 || !-[NSMutableArray count](self->readQueue, "count") && !self->currentRead) )
      {
        -[DLWQuicSocket closeWithError:](self, "closeWithError:", 0);
      }
    }
  }
}
