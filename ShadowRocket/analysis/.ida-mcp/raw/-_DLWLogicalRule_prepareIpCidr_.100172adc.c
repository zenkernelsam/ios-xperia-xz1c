// -[DLWLogicalRule prepareIpCidr] @ 0x100172adc
void __cdecl -[DLWLogicalRule prepareIpCidr](DLWLogicalRule *self, SEL a2)
{
  id v3; // x20
  $E1AA1FE6C807B816405987096B52B123 *v4; // x0
  $E1AA1FE6C807B816405987096B52B123 *rfc5280; // x0

  v3 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule parseResolved](self, "parseResolved"));
  v4 = ($E1AA1FE6C807B816405987096B52B123 *)malloc(0x10u);
  self->rfc5280 = v4;
  v4->var0 = 0;
  if ( (unsigned int)sub_100171E84(objc_msgSend(objc_retainAutorelease(v3), "UTF8String"), self->rfc5280) )
  {
    rfc5280 = self->rfc5280;
    if ( rfc5280->var0 )
    {
      free(rfc5280->var0);
      self->rfc5280->var0 = 0;
      rfc5280 = self->rfc5280;
    }
    free(rfc5280);
    self->rfc5280 = 0;
  }
  objc_release(v3);
}
