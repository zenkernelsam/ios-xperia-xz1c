// _crypto_stream_chacha20_ietf @ 0x100418664
__int64 __fastcall crypto_stream_chacha20_ietf(
        __int64 a1,
        unsigned __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8)
{
  if ( a2 >= 0x4000000001LL )
    sodium_misuse(a1, a2, a3, a4, a5, a6, a7, a8);
  return off_1007FEE10();
}
