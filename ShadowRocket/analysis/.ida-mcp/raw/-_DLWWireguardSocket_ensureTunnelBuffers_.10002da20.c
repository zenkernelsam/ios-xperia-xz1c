// -[DLWWireguardSocket ensureTunnelBuffers] @ 0x10002da20 size=0x84
bool __cdecl -[DLWWireguardSocket ensureTunnelBuffers](DLWWireguardSocket *self, SEL a2)
{
  char *readBuffer; // x0
  bool v4; // w8
  char *v5; // x8

  readBuffer = self->readBuffer;
  if ( !readBuffer )
  {
    readBuffer = (char *)calloc(1u, 0x820u);
    self->readBuffer = readBuffer;
  }
  if ( self->writeBuffer )
  {
    v4 = 1;
  }
  else
  {
    v5 = (char *)calloc(1u, 0x820u);
    self->writeBuffer = v5;
    readBuffer = self->readBuffer;
    v4 = v5 != 0;
  }
  return readBuffer && v4;
}