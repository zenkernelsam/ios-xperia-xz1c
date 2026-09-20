// -[DLWServer pinSHA256] @ 0x100068da8
id __cdecl -[DLWServer pinSHA256](DLWServer *self, SEL a2)
{
  NSString *v3; // x20
  NSUInteger v4; // x21
  NSData *raw_pin_sha256; // x0
  NSData *v6; // x0
  NSData *v7; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer hpkp](self, "hpkp"));
  v4 = -[NSString length](v3, "length");
  objc_release(v3);
  if ( v4 )
  {
    raw_pin_sha256 = self->_raw_pin_sha256;
    if ( raw_pin_sha256 )
    {
      if ( (void *)-[NSData length](raw_pin_sha256, "length") == (void *)32 )
        v6 = self->_raw_pin_sha256;
      else
        v6 = 0;
      v7 = objc_retain(v6);
    }
    else
    {
      os_unfair_lock_lock(&self->_lock);
      v7 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWServer parsePinSHA256](self, "parsePinSHA256"));
      os_unfair_lock_unlock(&self->_lock);
    }
  }
  else
  {
    v7 = 0;
  }
  return objc_autoreleaseReturnValue(v7);
}
