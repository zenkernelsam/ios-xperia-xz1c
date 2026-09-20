// -[DLWDNSServer pinSHA256] @ 0x1000785e0
id __cdecl -[DLWDNSServer pinSHA256](DLWDNSServer *self, SEL a2)
{
  NSData *pinSHA256; // x0
  NSDictionary *v4; // x20
  id v5; // x0
  void *v6; // x21
  id v7; // x22
  NSDictionary *v8; // x23
  NSData *v9; // x0
  NSData *v10; // x8

  pinSHA256 = self->_pinSHA256;
  if ( !pinSHA256 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dict](self, "dict"));
    v5 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v4, "objectForKeyedSubscript:", CFSTR("pin_sha256")));
    v6 = v5;
    if ( v5 )
    {
      v7 = objc_retain(v5);
    }
    else
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dict](self, "dict"));
      v7 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v8, "objectForKeyedSubscript:", CFSTR("pin-sha256")));
      objc_release(v8);
    }
    objc_release(v6);
    objc_release(v4);
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "hexToPinSHA256Data"));
    v10 = self->_pinSHA256;
    self->_pinSHA256 = v9;
    objc_release(v10);
    objc_release(v7);
    pinSHA256 = self->_pinSHA256;
  }
  return objc_retainAutoreleaseReturnValue(pinSHA256);
}
