// -[GCDAsyncSocket localPort6] @ 0x100219f40
unsigned __int16 __cdecl -[GCDAsyncSocket localPort6](GCDAsyncSocket *self, SEL a2)
{
  if ( self->socket6FD == -1 )
    return 0;
  else
    return -[GCDAsyncSocket localPortFromSocket6:](self, "localPortFromSocket6:");
}
