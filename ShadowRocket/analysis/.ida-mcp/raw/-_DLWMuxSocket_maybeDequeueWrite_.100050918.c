// -[DLWMuxSocket maybeDequeueWrite] @ 0x100050918
void __cdecl -[DLWMuxSocket maybeDequeueWrite](DLWMuxSocket *self, SEL a2)
{
  GCDAsyncWritePacket *v3; // x0
  GCDAsyncWritePacket *currentWrite; // x8
  unsigned int flags; // w8

  if ( !self->currentWrite && (self->flags & 2) != 0 )
  {
    if ( -[NSMutableArray count](self->writeQueue, "count") )
    {
      v3 = (GCDAsyncWritePacket *)objc_retainAutoreleasedReturnValue(-[NSMutableArray popObject](self->writeQueue, "popObject"));
      currentWrite = self->currentWrite;
      self->currentWrite = v3;
      objc_release(currentWrite);
      -[DLWMuxSocket setupWriteTimerWithTimeout:](self, "setupWriteTimerWithTimeout:", self->currentWrite->timeout);
      -[DLWMuxSocket doWriteData](self, "doWriteData");
    }
    else
    {
      flags = self->flags;
      if ( (flags & 0x40) != 0
        && ((flags & 0x20) == 0 || !-[NSMutableArray count](self->readQueue, "count") && !self->currentRead) )
      {
        -[DLWMuxSocket closeWithError:](self, "closeWithError:", 0);
      }
    }
  }
}
