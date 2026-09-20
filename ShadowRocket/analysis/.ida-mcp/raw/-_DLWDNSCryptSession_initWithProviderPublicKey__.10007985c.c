// -[DLWDNSCryptSession initWithProviderPublicKey:] @ 0x10007985c size=0xcc
DLWDNSCryptSession *__cdecl -[DLWDNSCryptSession initWithProviderPublicKey:](DLWDNSCryptSession *self, SEL a2, id a3)
{
  id v4; // x19
  DLWDNSCryptSession *v5; // x20
  DLWDNSCryptSession *v6; // x21
  NSData *v8; // x0
  NSData *providerPublicKey; // x8
  objc_super v10; // [xsp+0h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  v10.receiver = self;
  v10.super_class = (Class)&OBJC_CLASS___DLWDNSCryptSession;
  v5 = -[DLWDNSCryptSession init](&v10, "init");
  if ( v5
    && objc_msgSend(v4, "length") == (void *)32
    && (sodium_init() & 0x80000000) == 0
    && !(unsigned int)crypto_box_keypair((__int64)v5->_clientPublicKey, (__int64)v5->_clientSecretKey) )
  {
    v8 = (NSData *)objc_msgSend(v4, "copy");
    providerPublicKey = v5->_providerPublicKey;
    v5->_providerPublicKey = v8;
    objc_release(providerPublicKey);
    v5->_minimumUDPPacketLength = 256;
    v6 = objc_retain(v5);
  }
  else
  {
    v6 = 0;
  }
  objc_release(v4);
  objc_release(v5);
  return v6;
}