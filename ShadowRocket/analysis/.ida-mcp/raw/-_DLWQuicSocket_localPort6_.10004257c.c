// -[DLWQuicSocket localPort6] @ 0x10004257c
unsigned __int16 __cdecl -[DLWQuicSocket localPort6](DLWQuicSocket *self, SEL a2)
{
  if ( self->socket6FD == -1 )
    return 0;
  else
    return -[DLWQuicSocket localPortFromSocket6:](self, "localPortFromSocket6:");
}
