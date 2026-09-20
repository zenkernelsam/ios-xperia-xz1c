// -[DLWKcpAesGcmBlockCrypt encrypt:length:] @ 0x1003f3594
unsigned __int64 __cdecl -[DLWKcpAesGcmBlockCrypt encrypt:length:](
        DLWKcpAesGcmBlockCrypt *self,
        SEL a2,
        void *a3,
        unsigned __int64 a4)
{
  unsigned __int64 v4; // x19
  unsigned __int64 v5; // x21
  const evp_aead_st *v8; // x0
  __int64 v10; // [xsp+18h] [xbp-28h] BYREF

  v4 = a4;
  v5 = a4 - 12;
  if ( a4 >= 0xC )
  {
    v8 = -[DLWKcpAesGcmBlockCrypt aeadAlgorithm](self, "aeadAlgorithm");
    if ( v8 && -[DLWKcpAesGcmBlockCrypt initContextWithAEAD:](self, "initContextWithAEAD:", v8) )
    {
      v10 = 0;
      if ( (unsigned int)sub_100265674(&self->_ctx, (char *)a3 + 12, &v10, v4 + 4, a3, 12, (char *)a3 + 12, v5, 0, 0) == 1 )
        return v10 + 12;
      else
        return 0;
    }
    else
    {
      return 0;
    }
  }
  return v4;
}
