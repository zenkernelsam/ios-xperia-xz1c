// __crypto_aead_aegis128l_pick_best_implementation @ 0x10040741c
__int64 _crypto_aead_aegis128l_pick_best_implementation()
{
  off_1007FEDB8[0] = (__int64 (__fastcall *)(int, int, int, int, int, int, int, int, __int64))aegis128l_soft_implementation;
  if ( (unsigned int)sodium_runtime_has_armcrypto() )
    off_1007FEDB8[0] = (__int64 (__fastcall *)(int, int, int, int, int, int, int, int, __int64))aegis128l_armcrypto_implementation;
  return 0;
}
