// -[DLWLwipSocket lwipTcpDidClose] @ 0x100014bb0
char __cdecl -[DLWLwipSocket lwipTcpDidClose](DLWLwipSocket *self, SEL a2)
{
  -[DLWLwipSocket beginLwipCallback](self, "beginLwipCallback");
  self->flags |= 0x10u;
  -[DLWLwipSocket fulfillReadRequests](self, "fulfillReadRequests");
  return -[DLWLwipSocket endLwipCallback](self, "endLwipCallback");
}
