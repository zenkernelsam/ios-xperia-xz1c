// -[DLWAnyTLSSession maybeDequeueWrite] @ 0x100049514 size=0x88
void __cdecl -[DLWAnyTLSSession maybeDequeueWrite](DLWAnyTLSSession *self, SEL a2)
{
  DLWAnyTLSWritePacket *v3; // x0
  DLWAnyTLSWritePacket *currentWrite; // x8

  if ( !self->currentWrite )
  {
    if ( -[NSMutableArray count](self->writeQueue, "count") )
    {
      v3 = (DLWAnyTLSWritePacket *)objc_retainAutoreleasedReturnValue(-[NSMutableArray popObject](self->writeQueue, "popObject"));
      currentWrite = self->currentWrite;
      self->currentWrite = v3;
      objc_release(currentWrite);
    }
    else if ( !self->currentWrite )
    {
      return;
    }
  }
  -[DLWAnyTLSSession doWriteData](self, "doWriteData");
}