// -[DLWLwipSocket resetAfterImmediateConnectFailure] @ 0x100010390
void __cdecl -[DLWLwipSocket resetAfterImmediateConnectFailure](DLWLwipSocket *self, SEL a2)
{
  tcp_pcb *pcb4; // x0
  tcp_pcb *pcb6; // x0

  pcb4 = self->pcb4;
  if ( pcb4 )
  {
    sub_10001040C(pcb4, 1);
    self->pcb4 = 0;
  }
  pcb6 = self->pcb6;
  if ( pcb6 )
  {
    sub_10001040C(pcb6, 1);
    self->pcb6 = 0;
  }
  -[DLWLwipSocket endConnectTimeout](self, "endConnectTimeout");
  -[NSMutableArray removeAllObjects](self->readQueue, "removeAllObjects");
  -[NSMutableArray removeAllObjects](self->writeQueue, "removeAllObjects");
  -[DLWLwipSocket clearIncomingPbufQueue](self, "clearIncomingPbufQueue");
  -[DLWLwipSocket markActiveSocketClosed](self, "markActiveSocketClosed");
  self->flags &= 0xFFFFF3E0;
}
