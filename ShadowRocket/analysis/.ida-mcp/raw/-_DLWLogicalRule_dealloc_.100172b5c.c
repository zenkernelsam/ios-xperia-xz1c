// -[DLWLogicalRule dealloc] @ 0x100172b5c
void __cdecl -[DLWLogicalRule dealloc](DLWLogicalRule *self, SEL a2)
{
  $E1AA1FE6C807B816405987096B52B123 *rfc5280; // x0
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  rfc5280 = self->rfc5280;
  if ( rfc5280 )
  {
    if ( rfc5280->var0 )
    {
      free(rfc5280->var0);
      rfc5280 = self->rfc5280;
    }
    free(rfc5280);
    self->rfc5280 = 0;
  }
  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWLogicalRule;
  -[DLWLogicalRule dealloc](&v4, "dealloc");
}
