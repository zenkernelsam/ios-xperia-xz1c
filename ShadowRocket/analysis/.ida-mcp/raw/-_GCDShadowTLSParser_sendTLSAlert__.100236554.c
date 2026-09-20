// -[GCDShadowTLSParser sendTLSAlert:] @ 0x100236554
void __cdecl -[GCDShadowTLSParser sendTLSAlert:](GCDShadowTLSParser *self, SEL a2, int a3)
{
  int __buf; // [xsp+8h] [xbp-38h] BYREF
  _BYTE v5[3]; // [xsp+Dh] [xbp-33h] BYREF

  arc4random_buf(v5, 0x1Au);
  __buf = 437457685;
  write(a3, &__buf, 0x1Fu);
}
