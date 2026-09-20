// -[DLWDNSQuery httpsData] @ 0x1000a4df0
id __cdecl -[DLWDNSQuery httpsData](DLWDNSQuery *self, SEL a2)
{
  NSData *httpsData; // x0
  NSData *v4; // x0
  NSData *v5; // x8

  httpsData = self->_httpsData;
  if ( !httpsData )
  {
    v4 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWDNSQuery questionWithType:](self, "questionWithType:", 65));
    v5 = self->_httpsData;
    self->_httpsData = v4;
    objc_release(v5);
    httpsData = self->_httpsData;
  }
  ++self->_count;
  return objc_retainAutoreleaseReturnValue(httpsData);
}
