// -[DLWTailscaleSocket shouldInputLocalTCPPacketToLwip:] @ 0x1001365cc
// attributes: thunk
bool __cdecl -[DLWTailscaleSocket shouldInputLocalTCPPacketToLwip:](DLWTailscaleSocket *self, SEL a2, id a3)
{
  return -[DLWLowSocket containsLwipTCPFlowForInputPacket:](self, "containsLwipTCPFlowForInputPacket:", a3);
}
