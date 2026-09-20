// -[DLWDNSQuery aaaaData] @ 0x1000a4ea0
id __cdecl -[DLWDNSQuery aaaaData](DLWDNSQuery *self, SEL a2)
{
  NSData *aaaaData; // x0
  NSData *v4; // x0
  NSData *v5; // x8

  aaaaData = self->_aaaaData;
  if ( !aaaaData )
  {
    v4 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWDNSQuery questionWithType:](self, "questionWithType:", 28));
    v5 = self->_aaaaData;
    self->_aaaaData = v4;
    objc_release(v5);
    aaaaData = self->_aaaaData;
  }
  ++self->_count;
  return objc_retainAutoreleaseReturnValue(aaaaData);
}
