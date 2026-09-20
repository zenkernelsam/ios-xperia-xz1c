// -[DLWDNSQuery clear] @ 0x1000a5014
void __cdecl -[DLWDNSQuery clear](DLWDNSQuery *self, SEL a2)
{
  NSData *httpsData; // x0
  NSData *aaaaData; // x0
  NSData *aData; // x0

  httpsData = self->_httpsData;
  self->_httpsData = 0;
  objc_release(httpsData);
  aaaaData = self->_aaaaData;
  self->_aaaaData = 0;
  objc_release(aaaaData);
  aData = self->_aData;
  self->_aData = 0;
  objc_release(aData);
}
