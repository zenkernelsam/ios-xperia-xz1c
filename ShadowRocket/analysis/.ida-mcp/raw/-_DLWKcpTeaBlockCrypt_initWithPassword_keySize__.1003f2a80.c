// -[DLWKcpTeaBlockCrypt initWithPassword:keySize:] @ 0x1003f2a80
DLWKcpTeaBlockCrypt *__cdecl -[DLWKcpTeaBlockCrypt initWithPassword:keySize:](
        DLWKcpTeaBlockCrypt *self,
        SEL a2,
        id a3,
        signed __int64 a4)
{
  DLWKcpTeaBlockCrypt *v4; // x0
  DLWKcpTeaBlockCrypt *v5; // x19
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWKcpTeaBlockCrypt;
  v4 = -[DLWKcpBlockCrypt initWithPassword:keySize:](&v7, "initWithPassword:keySize:", a3, a4);
  v5 = v4;
  if ( v4 )
  {
    -[DLWKcpBlockCrypt setBlockSize:](v4, "setBlockSize:", 8);
    -[DLWKcpTeaBlockCrypt setRounds:](v5, "setRounds:", 16);
  }
  return v5;
}
