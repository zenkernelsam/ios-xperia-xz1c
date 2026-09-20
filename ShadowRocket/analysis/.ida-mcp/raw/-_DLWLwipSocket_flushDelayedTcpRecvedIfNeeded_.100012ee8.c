// -[DLWLwipSocket flushDelayedTcpRecvedIfNeeded] @ 0x100012ee8
void __cdecl -[DLWLwipSocket flushDelayedTcpRecvedIfNeeded](DLWLwipSocket *self, SEL a2)
{
  unsigned __int64 delayedTcpRecvedBytes; // x2

  if ( self->delayedTcpRecvedBytes
    && -[DLWLwipSocket receiveBufferSize](self, "receiveBufferSize") <= 0x80000
    && (self->pcb4 || self->pcb6) )
  {
    delayedTcpRecvedBytes = self->delayedTcpRecvedBytes;
    self->delayedTcpRecvedBytes = 0;
    -[DLWLwipSocket ackReceivedLength:pcb:](self, "ackReceivedLength:pcb:", delayedTcpRecvedBytes);
  }
}
