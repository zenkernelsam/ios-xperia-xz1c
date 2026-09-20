// -[GCDShadowTLSParser dealloc] @ 0x1002354e0
void __cdecl -[GCDShadowTLSParser dealloc](GCDShadowTLSParser *self, SEL a2)
{
  shadowtls_hamc_s *hmac; // x0
  GCDAsyncSocketPreBuffer *preBuffer; // x0
  GCDAsyncSocketPreBuffer *v5; // x0
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  hmac = self->hmac;
  if ( hmac )
  {
    free(hmac);
    self->hmac = 0;
  }
  preBuffer = self->preBuffer;
  if ( preBuffer )
  {
    -[GCDAsyncSocketPreBuffer reset](preBuffer, "reset");
    v5 = self->preBuffer;
    self->preBuffer = 0;
    objc_release(v5);
  }
  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___GCDShadowTLSParser;
  -[GCDShadowTLSParser dealloc](&v6, "dealloc");
}
