// -[DLWDoqSocket completeCurrentWrite:] @ 0x1001ce244 size=0x50
void __cdecl -[DLWDoqSocket completeCurrentWrite:](DLWDoqSocket *self, SEL a2, signed __int64 a3)
{
  DLWDoqWritePacket *currentWrite; // x0

  currentWrite = self->currentWrite;
  if ( currentWrite )
  {
    if ( currentWrite->streamId == a3 )
    {
      self->currentWrite = 0;
      objc_release(currentWrite);
      -[DLWDoqSocket maybeDequeueWrite](self, "maybeDequeueWrite");
    }
  }
}