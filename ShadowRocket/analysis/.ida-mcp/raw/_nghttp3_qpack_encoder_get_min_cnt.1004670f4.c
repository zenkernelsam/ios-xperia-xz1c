// _nghttp3_qpack_encoder_get_min_cnt @ 0x1004670f4
__int64 __fastcall nghttp3_qpack_encoder_get_min_cnt(__int64 a1)
{
  __int64 v2; // x1

  if ( nghttp3_pq_empty(a1 + 808) )
    sub_100526AC0();
  return *(_QWORD *)(nghttp3_pq_top((_QWORD *)(a1 + 808), v2) + 16);
}
