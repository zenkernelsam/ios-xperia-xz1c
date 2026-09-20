// -[DLWServer parsePinSHA256] @ 0x100068e4c
id __cdecl -[DLWServer parsePinSHA256](DLWServer *self, SEL a2)
{
  NSString *v3; // x20
  NSData *v4; // x0
  NSData *raw_pin_sha256; // x8
  NSData *v6; // x0

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer hpkp](self, "hpkp"));
  v4 = (NSData *)objc_retainAutoreleasedReturnValue(-[NSString hexToPinSHA256Data](v3, "hexToPinSHA256Data"));
  raw_pin_sha256 = self->_raw_pin_sha256;
  self->_raw_pin_sha256 = v4;
  objc_release(raw_pin_sha256);
  objc_release(v3);
  if ( (void *)-[NSData length](self->_raw_pin_sha256, "length") == (void *)32 )
    v6 = self->_raw_pin_sha256;
  else
    v6 = 0;
  return objc_retainAutoreleaseReturnValue(v6);
}
