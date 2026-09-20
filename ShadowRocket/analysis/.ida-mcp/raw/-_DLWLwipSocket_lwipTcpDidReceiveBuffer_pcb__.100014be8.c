// -[DLWLwipSocket lwipTcpDidReceiveBuffer:pcb:] @ 0x100014be8
char __cdecl -[DLWLwipSocket lwipTcpDidReceiveBuffer:pcb:](DLWLwipSocket *self, SEL a2, pbuf *a3, tcp_pcb *a4)
{
  pbuf *v4; // x21
  __int64 var2; // x2
  pbuf *incomingPbufTail; // x8
  pbuf *v8; // x8
  pbuf *v10; // x8
  unsigned int flags; // w8

  if ( !a3 )
    return 0;
  v4 = a3;
  -[DLWLwipSocket beginLwipCallback](self, "beginLwipCallback");
  var2 = v4->var2;
  incomingPbufTail = self->incomingPbufTail;
  if ( incomingPbufTail )
  {
    incomingPbufTail->var0 = v4;
    do
    {
      v8 = v4;
      v4 = v4->var0;
    }
    while ( v4 );
    self->incomingPbufTail = v8;
  }
  else
  {
    self->incomingPbufHead = v4;
    do
    {
      v10 = v4;
      v4 = v4->var0;
    }
    while ( v4 );
    self->incomingPbufTail = v10;
    self->incomingPbufOffset = 0;
  }
  self->incomingBytesAvailable += var2;
  -[DLWLwipSocket ackOrDelayReceivedLength:pcb:](self, "ackOrDelayReceivedLength:pcb:");
  flags = self->flags;
  if ( (flags & 0x400) != 0 )
  {
    -[DLWLwipSocket tryGracefulClose](self, "tryGracefulClose");
  }
  else if ( (flags & 0x80) != 0 )
  {
    -[DLWLwipSocket continueTLSHandshake](self, "continueTLSHandshake");
  }
  else
  {
    if ( (flags & 0x100) != 0 )
    {
      if ( self->opensslContext )
        -[DLWLwipSocket fillTLSPlainBuffer](self, "fillTLSPlainBuffer");
    }
    -[DLWLwipSocket fulfillReadRequests](self, "fulfillReadRequests");
  }
  return -[DLWLwipSocket endLwipCallback](self, "endLwipCallback");
}
