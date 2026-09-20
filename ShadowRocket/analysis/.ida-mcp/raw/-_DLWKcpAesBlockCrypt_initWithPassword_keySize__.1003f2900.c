// -[DLWKcpAesBlockCrypt initWithPassword:keySize:] @ 0x1003f2900
DLWKcpAesBlockCrypt *__cdecl -[DLWKcpAesBlockCrypt initWithPassword:keySize:](
        DLWKcpAesBlockCrypt *self,
        SEL a2,
        id a3,
        signed __int64 a4)
{
  DLWKcpAesBlockCrypt *v4; // x0
  DLWKcpAesBlockCrypt *v5; // x19
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWKcpAesBlockCrypt;
  v4 = -[DLWKcpBlockCrypt initWithPassword:keySize:](&v7, "initWithPassword:keySize:", a3, a4);
  v5 = v4;
  if ( v4 )
  {
    -[DLWKcpBlockCrypt setBlockSize:](v4, "setBlockSize:", 16);
    -[DLWKcpCCBlockCrypt setAlgorithm:](v5, "setAlgorithm:", 0);
  }
  return v5;
}
