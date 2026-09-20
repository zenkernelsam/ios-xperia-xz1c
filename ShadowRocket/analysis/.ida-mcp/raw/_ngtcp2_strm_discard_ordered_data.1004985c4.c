// _ngtcp2_strm_discard_ordered_data @ 0x1004985c4
__int64 __fastcall ngtcp2_strm_discard_ordered_data(__int64 a1, unsigned __int64 a2)
{
  __int64 result; // x0
  unsigned __int64 v5; // x0
  unsigned __int64 v6; // x21
  unsigned __int64 v7; // x22
  __int64 v8; // [xsp+8h] [xbp-28h] BYREF

  result = *(_QWORD *)(a1 + 112);
  if ( result )
  {
    v5 = ngtcp2_rob_data_at(result, &v8, a2);
    v6 = a2;
    if ( v5 )
    {
      v7 = v5;
      v6 = a2;
      do
      {
        ngtcp2_rob_pop(*(_QWORD **)(a1 + 112), v6, v7);
        v6 += v7;
        v7 = ngtcp2_rob_data_at(*(_QWORD *)(a1 + 112), &v8, v6);
      }
      while ( v7 );
    }
    return v6 - a2;
  }
  return result;
}
