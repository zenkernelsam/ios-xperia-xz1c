// -[DLWLowSocket containsLwipTCPFlowForInputPacket:] @ 0x100024ca4 size=0x8
bool __cdecl -[DLWLowSocket containsLwipTCPFlowForInputPacket:](DLWLowSocket *self, SEL a2, id a3)
{
  return -[DLWLwipContext containsTCPFlowForInputPacket:](self->_lwipContext, "containsTCPFlowForInputPacket:", a3);
}