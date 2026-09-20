// -[DLWDNSQuery aData] @ 0x1000a4e48
id __cdecl -[DLWDNSQuery aData](DLWDNSQuery *self, SEL a2)
{
  NSData *aData; // x0
  NSData *v4; // x0
  NSData *v5; // x8

  aData = self->_aData;
  if ( !aData )
  {
    v4 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWDNSQuery questionWithType:](self, "questionWithType:", 1));
    v5 = self->_aData;
    self->_aData = v4;
    objc_release(v5);
    aData = self->_aData;
  }
  ++self->_count;
  return objc_retainAutoreleaseReturnValue(aData);
}
