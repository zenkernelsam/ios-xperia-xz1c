// -[DLWKcpCast5BlockCrypt initWithPassword:keySize:] @ 0x1003f2a20
DLWKcpCast5BlockCrypt *__cdecl -[DLWKcpCast5BlockCrypt initWithPassword:keySize:](
        DLWKcpCast5BlockCrypt *self,
        SEL a2,
        id a3,
        signed __int64 a4)
{
  DLWKcpCast5BlockCrypt *v4; // x0
  DLWKcpCast5BlockCrypt *v5; // x19
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWKcpCast5BlockCrypt;
  v4 = -[DLWKcpBlockCrypt initWithPassword:keySize:](&v7, "initWithPassword:keySize:", a3, a4);
  v5 = v4;
  if ( v4 )
  {
    -[DLWKcpBlockCrypt setBlockSize:](v4, "setBlockSize:", 8);
    -[DLWKcpCCBlockCrypt setAlgorithm:](v5, "setAlgorithm:", 3);
  }
  return v5;
}
