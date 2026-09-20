// -[DLWKcpTwofishBlockCrypt initWithPassword:keySize:] @ 0x1003f2fa8
DLWKcpTwofishBlockCrypt *__cdecl -[DLWKcpTwofishBlockCrypt initWithPassword:keySize:](
        DLWKcpTwofishBlockCrypt *self,
        SEL a2,
        id a3,
        signed __int64 a4)
{
  DLWKcpTwofishBlockCrypt *v4; // x0
  DLWKcpTwofishBlockCrypt *v5; // x19
  NSData *v6; // x20
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWKcpTwofishBlockCrypt;
  v4 = -[DLWKcpBlockCrypt initWithPassword:keySize:](&v8, "initWithPassword:keySize:", a3, a4);
  v5 = v4;
  if ( v4 )
  {
    Twofish_initialise(-[DLWKcpBlockCrypt setBlockSize:](v4, "setBlockSize:", 16));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWKcpBlockCrypt derivedKey](v5, "derivedKey"));
    Twofish_prepare_key(-[NSData bytes](objc_retainAutorelease(v6), "bytes"), 32, &v5->key);
    objc_release(v6);
  }
  return v5;
}
