// -[GCDAsyncSocket connectedPort4] @ 0x100219e98
unsigned __int16 __cdecl -[GCDAsyncSocket connectedPort4](GCDAsyncSocket *self, SEL a2)
{
  if ( self->socket4FD == -1 )
    return 0;
  else
    return -[GCDAsyncSocket connectedPortFromSocket4:](self, "connectedPortFromSocket4:");
}
