// -[GCDShadowTLSParser hasBytesToRead] @ 0x100235e18
signed __int64 __cdecl -[GCDShadowTLSParser hasBytesToRead](GCDShadowTLSParser *self, SEL a2)
{
  if ( self->preBuffer
    && -[GCDShadowTLSParser version](self, "version") == 3
    && (self->hmac[2].var1.var0.data[10] & 8) != 0 )
  {
    return -[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes");
  }
  else
  {
    return 0;
  }
}
