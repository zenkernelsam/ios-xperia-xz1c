// -[DLWLwipSocket lwipTcpDidSentDataWithLength:] @ 0x100014cb8
char __cdecl -[DLWLwipSocket lwipTcpDidSentDataWithLength:](DLWLwipSocket *self, SEL a2, unsigned __int64 a3)
{
  unsigned int flags; // w8

  -[DLWLwipSocket beginLwipCallback](self, "beginLwipCallback", a3);
  -[DLWLwipSocket drainWrites](self, "drainWrites");
  flags = self->flags;
  if ( (flags & 0x80) != 0 )
  {
    -[DLWLwipSocket continueTLSHandshake](self, "continueTLSHandshake");
    flags = self->flags;
  }
  if ( (flags & 0x400) != 0 )
    -[DLWLwipSocket tryGracefulClose](self, "tryGracefulClose");
  else
    -[DLWLwipSocket maybeCloseAfterWrites](self, "maybeCloseAfterWrites");
  return -[DLWLwipSocket endLwipCallback](self, "endLwipCallback");
}
