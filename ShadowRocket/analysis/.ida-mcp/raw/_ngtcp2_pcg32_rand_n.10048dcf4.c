// _ngtcp2_pcg32_rand_n @ 0x10048dcf4
unsigned __int64 __fastcall ngtcp2_pcg32_rand_n(unsigned __int64 *a1, __int64 a2)
{
  unsigned __int64 v2; // x8

  if ( !(_DWORD)a2 )
    sub_10052AB48(a1, a2);
  v2 = *a1;
  *a1 = 0x5851F42D4C957F2DLL * *a1 + 0x14057B7EF767814FLL;
  return ((unsigned int)__ROR4__((v2 >> 45) ^ (v2 >> 27), v2 >> 59) * (unsigned __int64)(unsigned int)a2) >> 32;
}
