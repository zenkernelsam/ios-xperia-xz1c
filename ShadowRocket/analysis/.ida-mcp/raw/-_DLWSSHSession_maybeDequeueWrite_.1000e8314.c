// -[DLWSSHSession maybeDequeueWrite] @ 0x1000e8314 size=0xa4
void __cdecl -[DLWSSHSession maybeDequeueWrite](DLWSSHSession *self, SEL a2)
{
  DLWSSHWritePacket *v3; // x0
  DLWSSHWritePacket *currentWrite; // x8

  if ( !self->currentWrite && -[NSMutableArray count](self->writeQueue, "count") )
  {
    v3 = (DLWSSHWritePacket *)objc_retainAutoreleasedReturnValue(-[NSMutableArray popObject](self->writeQueue, "popObject"));
    currentWrite = self->currentWrite;
    self->currentWrite = v3;
    objc_release(currentWrite);
    if ( (self->flags & 0x100) != 0 )
      -[DLWSSHSession doWriteData](self, "doWriteData");
    else
      -[DLWSSHSession libssh_pump_session](self, "libssh_pump_session");
  }
}