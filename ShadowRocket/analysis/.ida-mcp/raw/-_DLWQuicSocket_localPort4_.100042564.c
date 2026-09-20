// -[DLWQuicSocket localPort4] @ 0x100042564
unsigned __int16 __cdecl -[DLWQuicSocket localPort4](DLWQuicSocket *self, SEL a2)
{
  if ( self->socket4FD == -1 )
    return 0;
  else
    return -[DLWQuicSocket localPortFromSocket4:](self, "localPortFromSocket4:");
}
