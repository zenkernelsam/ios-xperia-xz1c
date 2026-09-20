// -[DLWKcpAesGcmBlockCrypt decrypt:length:] @ 0x1003f3638
unsigned __int64 __cdecl -[DLWKcpAesGcmBlockCrypt decrypt:length:](
        DLWKcpAesGcmBlockCrypt *self,
        SEL a2,
        void *a3,
        unsigned __int64 a4)
{
  __int64 v4; // x29
  __int64 v5; // x30
  unsigned __int64 result; // x0
  _QWORD v10[7]; // [xsp+18h] [xbp-38h] BYREF

  if ( a4 < 0x1C )
    return 0;
  v10[5] = v4;
  v10[6] = v5;
  result = -[DLWKcpAesGcmBlockCrypt aeadAlgorithm](self, "aeadAlgorithm");
  if ( result )
  {
    if ( -[DLWKcpAesGcmBlockCrypt initContextWithAEAD:](self, "initContextWithAEAD:", result) )
    {
      v10[0] = 0;
      if ( (unsigned int)sub_100265AC8(
                           &self->_ctx,
                           (char *)a3 + 12,
                           v10,
                           a4 - 12,
                           a3,
                           12,
                           (char *)a3 + 12,
                           a4 - 12,
                           0,
                           0) == 1 )
        return v10[0] + 12LL;
      else
        return 0;
    }
    else
    {
      return 0;
    }
  }
  return result;
}
