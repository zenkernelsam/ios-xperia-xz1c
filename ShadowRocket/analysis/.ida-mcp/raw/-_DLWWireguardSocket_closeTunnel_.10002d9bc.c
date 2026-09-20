// -[DLWWireguardSocket closeTunnel] @ 0x10002d9bc size=0x64
void __cdecl -[DLWWireguardSocket closeTunnel](DLWWireguardSocket *self, SEL a2)
{
  wireguard_tunnel *tunnel; // x0
  char *readBuffer; // x0
  char *writeBuffer; // x0

  tunnel = self->tunnel;
  if ( tunnel )
  {
    tunnel_free(tunnel, a2);
    self->tunnel = 0;
  }
  readBuffer = self->readBuffer;
  if ( readBuffer )
  {
    free(readBuffer);
    self->readBuffer = 0;
  }
  writeBuffer = self->writeBuffer;
  if ( writeBuffer )
  {
    free(writeBuffer);
    self->writeBuffer = 0;
  }
}