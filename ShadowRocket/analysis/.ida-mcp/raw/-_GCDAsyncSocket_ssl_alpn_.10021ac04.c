// -[GCDAsyncSocket ssl_alpn] @ 0x10021ac04
id __cdecl -[GCDAsyncSocket ssl_alpn](GCDAsyncSocket *self, SEL a2)
{
  const void *ValueAtIndex; // x0
  void *v4; // x19
  __int64 *opensslContext; // x0
  id v7; // x0
  unsigned int v8; // [xsp+4h] [xbp-1Ch] BYREF
  CFArrayRef protocols; // [xsp+8h] [xbp-18h] BYREF

  if ( (self->config & 0x20) != 0 )
  {
    opensslContext = (__int64 *)self->opensslContext;
    if ( opensslContext )
    {
      protocols = 0;
      v8 = 0;
      OpenSSLGetAlpnSelected(opensslContext, (__int64)&protocols, (__int64)&v8);
      if ( protocols )
      {
        if ( v8 )
        {
          v7 = objc_alloc((Class)&OBJC_CLASS___NSString);
          return objc_autoreleaseReturnValue(objc_msgSend(v7, "initWithBytes:length:encoding:", protocols, v8, 4));
        }
      }
    }
  }
  else if ( self->sslContext )
  {
    if ( (unsigned int)sub_10051E77C(2, 11, 0, 0) )
    {
      protocols = 0;
      SSLCopyALPNProtocols(self->sslContext, &protocols);
      if ( protocols )
      {
        if ( CFArrayGetCount(protocols) )
        {
          ValueAtIndex = CFArrayGetValueAtIndex(protocols, 0);
          v4 = (void *)CFRetain(ValueAtIndex);
          CFRelease(protocols);
          return objc_autoreleaseReturnValue(v4);
        }
        if ( protocols )
          CFRelease(protocols);
      }
    }
  }
  return objc_autoreleaseReturnValue(0);
}
