// -[DLWKcp3DesBlockCrypt initWithPassword:keySize:] @ 0x1003f29c0
DLWKcp3DesBlockCrypt *__cdecl -[DLWKcp3DesBlockCrypt initWithPassword:keySize:](
        DLWKcp3DesBlockCrypt *self,
        SEL a2,
        id a3,
        signed __int64 a4)
{
  DLWKcp3DesBlockCrypt *v4; // x0
  DLWKcp3DesBlockCrypt *v5; // x19
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWKcp3DesBlockCrypt;
  v4 = -[DLWKcpBlockCrypt initWithPassword:keySize:](&v7, "initWithPassword:keySize:", a3, a4);
  v5 = v4;
  if ( v4 )
  {
    -[DLWKcpBlockCrypt setBlockSize:](v4, "setBlockSize:", 8);
    -[DLWKcpCCBlockCrypt setAlgorithm:](v5, "setAlgorithm:", 2);
  }
  return v5;
}
