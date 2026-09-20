// -[GCDShadowTLSParser waitHandshake] @ 0x100235580
bool __cdecl -[GCDShadowTLSParser waitHandshake](GCDShadowTLSParser *self, SEL a2)
{
  return self->handshake_state == 1;
}
