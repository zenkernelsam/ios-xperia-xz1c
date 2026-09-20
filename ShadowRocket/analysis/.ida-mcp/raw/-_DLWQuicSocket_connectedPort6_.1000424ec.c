// -[DLWQuicSocket connectedPort6] @ 0x1000424ec
unsigned __int16 __cdecl -[DLWQuicSocket connectedPort6](DLWQuicSocket *self, SEL a2)
{
  if ( self->socket6FD == -1 )
    return 0;
  else
    return -[DLWQuicSocket connectedPortFromSocket6:](self, "connectedPortFromSocket6:");
}
