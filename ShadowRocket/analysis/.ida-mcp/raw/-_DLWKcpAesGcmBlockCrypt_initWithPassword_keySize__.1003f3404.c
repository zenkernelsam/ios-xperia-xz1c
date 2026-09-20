// -[DLWKcpAesGcmBlockCrypt initWithPassword:keySize:] @ 0x1003f3404
DLWKcpAesGcmBlockCrypt *__cdecl -[DLWKcpAesGcmBlockCrypt initWithPassword:keySize:](
        DLWKcpAesGcmBlockCrypt *self,
        SEL a2,
        id a3,
        signed __int64 a4)
{
  DLWKcpAesGcmBlockCrypt *v4; // x0
  DLWKcpAesGcmBlockCrypt *v5; // x19
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWKcpAesGcmBlockCrypt;
  v4 = -[DLWKcpBlockCrypt initWithPassword:keySize:](&v7, "initWithPassword:keySize:", a3, a4);
  v5 = v4;
  if ( v4 )
  {
    -[DLWKcpBlockCrypt setAeadMode:](v4, "setAeadMode:", 1);
    sub_10026538C(&v5->_ctx);
    v5->_ctxInitialized = 0;
  }
  return v5;
}
