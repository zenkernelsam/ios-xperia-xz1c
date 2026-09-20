// -[DLWLwipSocket lwipTcpDidPoll] @ 0x100014d0c
char __cdecl -[DLWLwipSocket lwipTcpDidPoll](DLWLwipSocket *self, SEL a2)
{
  -[DLWLwipSocket beginLwipCallback](self, "beginLwipCallback");
  if ( (self->flags & 0x400) != 0 )
    -[DLWLwipSocket tryGracefulClose](self, "tryGracefulClose");
  return -[DLWLwipSocket endLwipCallback](self, "endLwipCallback");
}
