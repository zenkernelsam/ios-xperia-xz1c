// -[DLWServer parseRawPublicKey] @ 0x100068f24
id __cdecl -[DLWServer parseRawPublicKey](DLWServer *self, SEL a2)
{
  NSString *v3; // x21
  NSData *v4; // x0
  NSData *raw_public_key; // x8
  NSData *v6; // x0
  NSData *v7; // x0
  NSData *v8; // x8

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer publicKey](self, "publicKey"));
  v4 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBase64UrlEncodedString:](&OBJC_CLASS___NSData, "dataWithBase64UrlEncodedString:", v3));
  raw_public_key = self->_raw_public_key;
  self->_raw_public_key = v4;
  objc_release(raw_public_key);
  objc_release(v3);
  v6 = self->_raw_public_key;
  if ( !v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
    v8 = self->_raw_public_key;
    self->_raw_public_key = v7;
    objc_release(v8);
    v6 = self->_raw_public_key;
  }
  return objc_retainAutoreleaseReturnValue(v6);
}
