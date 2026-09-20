// -[GCDAsyncSocket maybeDequeueWrite] @ 0x10021da10
void __cdecl -[GCDAsyncSocket maybeDequeueWrite](GCDAsyncSocket *self, SEL a2)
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
      if ( (unsigned int)-[GCDAsyncWritePacket isKindOfClass:](
                           self->currentWrite,
                           "isKindOfClass:",
                           +[GCDAsyncSpecialPacket class](&OBJC_CLASS___GCDAsyncSpecialPacket, "class")) )
      {
        self->flags |= 0x1000u;
        -[GCDAsyncSocket maybeStartTLS](self, "maybeStartTLS");
      }
      else
      {
        -[GCDAsyncSocket setupWriteTimerWithTimeout:](self, "setupWriteTimerWithTimeout:", self->currentWrite->timeout);
        -[GCDAsyncSocket doWriteData](self, "doWriteData");
      }
    }
    else
    {
      flags = self->flags;
      if ( (flags & 0x40) != 0
        && ((flags & 0x20) == 0 || !-[NSMutableArray count](self->readQueue, "count") && !self->currentRead) )
      {
        -[GCDAsyncSocket closeWithError:](self, "closeWithError:", 0);
      }
    }
  }
}
