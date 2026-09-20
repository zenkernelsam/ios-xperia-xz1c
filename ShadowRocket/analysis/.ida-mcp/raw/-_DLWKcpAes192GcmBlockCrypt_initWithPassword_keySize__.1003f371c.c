// -[DLWKcpAes192GcmBlockCrypt initWithPassword:keySize:] @ 0x1003f371c
DLWKcpAes192GcmBlockCrypt *__cdecl -[DLWKcpAes192GcmBlockCrypt initWithPassword:keySize:](
        DLWKcpAes192GcmBlockCrypt *self,
        SEL a2,
        id a3,
        signed __int64 a4)
{
  objc_super v5; // [xsp+0h] [xbp-10h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWKcpAes192GcmBlockCrypt;
  return -[DLWKcpAesGcmBlockCrypt initWithPassword:keySize:](&v5, "initWithPassword:keySize:", a3, 24);
}
