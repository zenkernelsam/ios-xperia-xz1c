// -[GCDShadowTLSParser handshake] @ 0x100235548
void __cdecl -[GCDShadowTLSParser handshake](GCDShadowTLSParser *self, SEL a2)
{
  self->handshake_state = 2;
  if ( -[GCDShadowTLSParser version](self, "version") != 3 )
    self->hmac->var2.var2 = 0;
}
