// -[DLWQuicSocket connectedPort4] @ 0x1000424d4
unsigned __int16 __cdecl -[DLWQuicSocket connectedPort4](DLWQuicSocket *self, SEL a2)
{
  if ( self->socket4FD == -1 )
    return 0;
  else
    return -[DLWQuicSocket connectedPortFromSocket4:](self, "connectedPortFromSocket4:");
}
