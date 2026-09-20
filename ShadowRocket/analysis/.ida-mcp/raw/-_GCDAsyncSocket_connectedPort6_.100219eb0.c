// -[GCDAsyncSocket connectedPort6] @ 0x100219eb0
unsigned __int16 __cdecl -[GCDAsyncSocket connectedPort6](GCDAsyncSocket *self, SEL a2)
{
  if ( self->socket6FD == -1 )
    return 0;
  else
    return -[GCDAsyncSocket connectedPortFromSocket6:](self, "connectedPortFromSocket6:");
}
