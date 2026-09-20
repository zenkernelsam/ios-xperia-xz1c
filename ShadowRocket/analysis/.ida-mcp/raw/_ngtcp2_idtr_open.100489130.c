// _ngtcp2_idtr_open @ 0x100489130
__int64 __fastcall ngtcp2_idtr_open(__int64 a1, __int64 a2)
{
  __int64 v3; // x19

  v3 = a2 >> 2;
  if ( (unsigned int)ngtcp2_gaptr_is_pushed(a1, a2 >> 2, 1) )
    return 4294967089LL;
  else
    return ngtcp2_gaptr_push(a1, v3, 1);
}
