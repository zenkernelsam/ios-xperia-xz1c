// -[DLWKcpSession maybeDequeueWrite] @ 0x10016dc00 size=0xa0
void __cdecl -[DLWKcpSession maybeDequeueWrite](DLWKcpSession *self, SEL a2)
{
  DLWKcpWritePacket *v3; // x0
  DLWKcpWritePacket *currentWrite; // x8

  if ( !self->currentWrite && -[NSMutableArray count](self->writeQueue, "count") )
  {
    v3 = (DLWKcpWritePacket *)objc_retainAutoreleasedReturnValue(-[NSMutableArray popObject](self->writeQueue, "popObject"));
    currentWrite = self->currentWrite;
    self->currentWrite = v3;
    objc_release(currentWrite);
    if ( (self->flags & 0x20) != 0 )
      -[DLWKcpSession kcpFlush](self, "kcpFlush");
    else
      -[DLWKcpSession doWriteData](self, "doWriteData");
  }
}