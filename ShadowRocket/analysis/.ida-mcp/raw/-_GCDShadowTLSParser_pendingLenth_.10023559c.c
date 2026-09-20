// -[GCDShadowTLSParser pendingLenth] @ 0x10023559c
signed __int64 __cdecl -[GCDShadowTLSParser pendingLenth](GCDShadowTLSParser *self, SEL a2)
{
  unsigned __int64 var0; // x8

  var0 = self->hmac->var2.var0;
  if ( var0 > 6 )
    return 0;
  else
    return qword_1005C94C0[var0];
}
