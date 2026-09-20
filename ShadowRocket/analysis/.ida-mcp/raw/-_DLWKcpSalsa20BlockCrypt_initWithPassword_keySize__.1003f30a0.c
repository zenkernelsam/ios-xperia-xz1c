// -[DLWKcpSalsa20BlockCrypt initWithPassword:keySize:] @ 0x1003f30a0
DLWKcpSalsa20BlockCrypt *__cdecl -[DLWKcpSalsa20BlockCrypt initWithPassword:keySize:](
        DLWKcpSalsa20BlockCrypt *self,
        SEL a2,
        id a3,
        signed __int64 a4)
{
  DLWKcpSalsa20BlockCrypt *v4; // x0
  DLWKcpSalsa20BlockCrypt *v5; // x19
  unsigned __int8 *key; // x21
  NSData *v7; // x20
  _OWORD *v8; // x0
  __int128 v9; // q0
  objc_super v11; // [xsp+0h] [xbp-30h] BYREF

  v11.receiver = self;
  v11.super_class = (Class)&OBJC_CLASS___DLWKcpSalsa20BlockCrypt;
  v4 = -[DLWKcpBlockCrypt initWithPassword:keySize:](&v11, "initWithPassword:keySize:", a3, a4);
  v5 = v4;
  if ( v4 )
  {
    key = v4->key;
    v7 = objc_retainAutoreleasedReturnValue(-[DLWKcpBlockCrypt derivedKey](v4, "derivedKey"));
    v8 = -[NSData bytes](objc_retainAutorelease(v7), "bytes");
    v9 = v8[1];
    *(_OWORD *)key = *v8;
    *(_OWORD *)&v5->key[16] = v9;
    objc_release(v7);
    sodium_init();
  }
  return v5;
}
