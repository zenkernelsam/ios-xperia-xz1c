// -[GCDAsyncSocket maybeDequeueRead] @ 0x10021be08
void __cdecl -[GCDAsyncSocket maybeDequeueRead](GCDAsyncSocket *self, SEL a2)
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
      if ( (unsigned int)-[GCDAsyncReadPacket isKindOfClass:](
                           self->currentRead,
                           "isKindOfClass:",
                           +[GCDAsyncSpecialPacket class](&OBJC_CLASS___GCDAsyncSpecialPacket, "class")) )
      {
        self->flags |= 0x800u;
        -[GCDAsyncSocket maybeStartTLS](self, "maybeStartTLS");
      }
      else
      {
        -[GCDAsyncSocket setupReadTimerWithTimeout:](self, "setupReadTimerWithTimeout:", self->currentRead->timeout);
        -[GCDAsyncSocket doReadData](self, "doReadData");
      }
    }
    else
    {
      flags = self->flags;
      if ( (flags & 0x20) != 0 )
      {
        if ( (flags & 0x40) == 0 || !-[NSMutableArray count](self->writeQueue, "count") && !self->currentWrite )
          -[GCDAsyncSocket closeWithError:](self, "closeWithError:", 0);
      }
      else if ( (flags & 0x2000) != 0
             && ((self->config & 0x40) == 0 || !-[GCDXTLSParser isDirectIn](self->xtlsParser, "isDirectIn")) )
      {
        -[GCDAsyncSocket flushSSLBuffers](self, "flushSSLBuffers");
        if ( !-[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes") )
          -[GCDAsyncSocket resumeReadSource](self, "resumeReadSource");
      }
    }
  }
}
