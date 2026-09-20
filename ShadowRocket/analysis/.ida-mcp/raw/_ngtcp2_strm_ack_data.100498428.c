// _ngtcp2_strm_ack_data @ 0x100498428
__int64 __fastcall ngtcp2_strm_ack_data(__int64 *a1, __int64 a2, __int64 a3)
{
  __int64 v6; // x0
  __int64 result; // x0
  __int64 v8; // x0
  __int64 v9; // x22

  v6 = a1[3];
  if ( !v6 )
  {
    if ( a1[4] == a2 )
    {
      a1[4] = a2 + a3;
      return 0;
    }
    v8 = ngtcp2_mem_malloc(a1[21], 136);
    if ( !v8 )
      return 4294966795LL;
    v9 = v8;
    ngtcp2_gaptr_init(v8, a1[21]);
    a1[3] = v9;
    result = ngtcp2_gaptr_push(v9, 0, a1[4]);
    if ( (_DWORD)result )
      return result;
    v6 = a1[3];
  }
  result = ngtcp2_gaptr_push(v6, a2, a3);
  if ( !(_DWORD)result )
  {
    if ( (unsigned __int64)ngtcp2_ksl_len(a1[3]) <= 0xF9F )
      return 0;
    else
      return 4294967068LL;
  }
  return result;
}
