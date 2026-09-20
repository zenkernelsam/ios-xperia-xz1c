// -[DLWHysteriaSession resendHyteria2AuthRequest] @ 0x1001a19cc size=0xb0
void __cdecl -[DLWHysteriaSession resendHyteria2AuthRequest](DLWHysteriaSession *self, SEL a2)
{
  DLWHysteriaWritePacket *currentWrite; // x2
  DLWHysteriaWritePacket *v4; // x0

  self->flags = self->flags & 0xFFFFE7FE | 0x1000;
  currentWrite = self->currentWrite;
  if ( currentWrite )
  {
    if ( currentWrite->number )
    {
      -[DLWHysteriaSession notifyDidCloseWithStreamId:](self, "notifyDidCloseWithStreamId:", currentWrite->streamId);
    }
    else
    {
      -[NSMutableArray insertObject:atIndex:](self->writeQueue, "insertObject:atIndex:");
      self->currentWrite->bytesDone = 0;
    }
    v4 = self->currentWrite;
    self->currentWrite = 0;
    objc_release(v4);
  }
  -[DLWHysteriaSession setupHTTP3](self, "setupHTTP3");
  if ( -[DLWHysteriaSession sendHyteria2AuthRequest](self, "sendHyteria2AuthRequest") )
    -[DLWHysteriaSession flushEgress](self, "flushEgress");
  else
    -[DLWHysteriaSession reconnect](self, "reconnect");
}