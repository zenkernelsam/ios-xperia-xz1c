// -[DLWDoqSocket maybeDequeueWrite] @ 0x1001ce294 size=0xcc
void __cdecl -[DLWDoqSocket maybeDequeueWrite](DLWDoqSocket *self, SEL a2)
{
  id v3; // x20
  DLWDoqWritePacket *v4; // x0
  DLWDoqWritePacket *currentWrite; // x8

  if ( !self->currentWrite && -[NSMutableArray count](self->pendings, "count") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[NSMutableArray popObject](self->pendings, "popObject"));
    v4 = -[DLWDoqWritePacket initWithData:prefix:](
           objc_alloc(&OBJC_CLASS___DLWDoqWritePacket),
           "initWithData:prefix:",
           v3,
           (self->flags & 0x60) == 32);
    currentWrite = self->currentWrite;
    self->currentWrite = v4;
    objc_release(currentWrite);
    if ( (self->flags & 1) != 0 )
      -[DLWDoqSocket doWriteData](self, "doWriteData");
    objc_release(v3);
  }
}