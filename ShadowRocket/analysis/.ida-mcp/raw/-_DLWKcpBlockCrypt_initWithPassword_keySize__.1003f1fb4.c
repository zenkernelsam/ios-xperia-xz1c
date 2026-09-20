// -[DLWKcpBlockCrypt initWithPassword:keySize:] @ 0x1003f1fb4
DLWKcpBlockCrypt *__cdecl -[DLWKcpBlockCrypt initWithPassword:keySize:](
        DLWKcpBlockCrypt *self,
        SEL a2,
        id a3,
        signed __int64 a4)
{
  id v6; // x20
  DLWKcpBlockCrypt *v7; // x21
  NSData *v8; // x22
  objc_super v10; // [xsp+8h] [xbp-78h] BYREF
  uint8_t derivedKey[32]; // [xsp+18h] [xbp-68h] BYREF

  v6 = objc_retain(a3);
  v10.receiver = self;
  v10.super_class = (Class)&OBJC_CLASS___DLWKcpBlockCrypt;
  v7 = -[DLWKcpBlockCrypt init](&v10, "init");
  if ( v7 )
  {
    CCKeyDerivationPBKDF(
      2u,
      (const char *)objc_msgSend(objc_retainAutorelease(v6), "UTF8String"),
      (size_t)objc_msgSend(v6, "length"),
      (const uint8_t *)objc_msgSend(CFSTR("kcp-go"), "UTF8String"),
      (size_t)objc_msgSend(CFSTR("kcp-go"), "length"),
      1u,
      0x1000u,
      derivedKey,
      0x20u);
    v8 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", derivedKey, 32));
    -[DLWKcpBlockCrypt setDerivedKey:](v7, "setDerivedKey:", v8);
    objc_release(v8);
    -[DLWKcpBlockCrypt setKeySize:](v7, "setKeySize:", a4);
  }
  objc_release(v6);
  return v7;
}
