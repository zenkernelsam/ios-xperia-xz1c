// -[DLWKcpXorBlockCrypt initWithPassword:] @ 0x1003f31bc
DLWKcpXorBlockCrypt *__cdecl -[DLWKcpXorBlockCrypt initWithPassword:](DLWKcpXorBlockCrypt *self, SEL a2, id a3)
{
  DLWKcpXorBlockCrypt *v3; // x0
  DLWKcpXorBlockCrypt *v4; // x19
  NSData *v5; // x20
  const char *v6; // x21
  NSData *v7; // x22
  objc_super v9; // [xsp+10h] [xbp-50h] BYREF

  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWKcpXorBlockCrypt;
  v3 = -[DLWKcpBlockCrypt initWithPassword:keySize:](&v9, "initWithPassword:keySize:", a3, 32);
  v4 = v3;
  if ( v3 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWKcpBlockCrypt derivedKey](v3, "derivedKey"));
    v6 = -[NSData bytes](objc_retainAutorelease(v5), "bytes");
    v7 = objc_retainAutoreleasedReturnValue(-[DLWKcpBlockCrypt derivedKey](v4, "derivedKey"));
    CCKeyDerivationPBKDF(
      2u,
      v6,
      -[NSData length](v7, "length"),
      (const uint8_t *)objc_msgSend(CFSTR("sH3CIVoF#rWLtJo6"), "UTF8String"),
      (size_t)objc_msgSend(CFSTR("sH3CIVoF#rWLtJo6"), "length"),
      1u,
      0x20u,
      v4->xortbl,
      0x800u);
    objc_release(v7);
    objc_release(v5);
  }
  return v4;
}
