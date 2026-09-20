// -[DLWServer rawPublicKey] @ 0x100068eb8
id __cdecl -[DLWServer rawPublicKey](DLWServer *self, SEL a2)
{
  NSData *raw_public_key; // x0
  NSData *v4; // x20

  if ( -[NSString length](self->_publicKey, "length") )
  {
    raw_public_key = self->_raw_public_key;
    if ( raw_public_key )
    {
      v4 = objc_retain(raw_public_key);
    }
    else
    {
      os_unfair_lock_lock(&self->_lock);
      v4 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWServer parseRawPublicKey](self, "parseRawPublicKey"));
      os_unfair_lock_unlock(&self->_lock);
    }
  }
  else
  {
    v4 = 0;
  }
  return objc_autoreleaseReturnValue(v4);
}
