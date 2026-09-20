// -[DLWLwipSocket ackOrDelayReceivedLength:pcb:] @ 0x100012e84 size=0x64
void __cdecl -[DLWLwipSocket ackOrDelayReceivedLength:pcb:](
        DLWLwipSocket *self,
        SEL a2,
        unsigned __int64 a3,
        tcp_pcb *a4)
{
  if ( a3 )
  {
    if ( -[DLWLwipSocket receiveBufferSize](self, "receiveBufferSize") <= 0x100000 )
      -[DLWLwipSocket ackReceivedLength:pcb:](self, "ackReceivedLength:pcb:", a3, a4);
    else
      self->delayedTcpRecvedBytes += a3;
  }
}