// _crypto_stream_chacha20_ietf_xor_ic @ 0x100418690
__int64 __fastcall crypto_stream_chacha20_ietf_xor_ic(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8)
{
  if ( (unsigned __int64)&_mh_execute_header - ((unsigned __int64)(a3 + 63) >> 6) < (unsigned int)a5 )
    sodium_misuse(a1, a2, a3, a4, a5, a6, a7, a8);
  return off_1007FEE20();
}
