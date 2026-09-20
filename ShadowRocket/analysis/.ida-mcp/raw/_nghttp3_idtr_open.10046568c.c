// _nghttp3_idtr_open @ 0x10046568c
__int64 __fastcall nghttp3_idtr_open(__int64 a1, __int64 a2)
{
  __int64 v3; // x19

  v3 = a2 >> 2;
  if ( (unsigned int)nghttp3_gaptr_is_pushed(a1, a2 >> 2, 1) )
    return 4294967192LL;
  else
    return nghttp3_gaptr_push(a1, v3, 1);
}
