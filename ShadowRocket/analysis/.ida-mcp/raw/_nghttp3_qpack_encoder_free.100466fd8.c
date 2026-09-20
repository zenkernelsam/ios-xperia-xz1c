// _nghttp3_qpack_encoder_free @ 0x100466fd8
__int64 __fastcall nghttp3_qpack_encoder_free(__int64 *a1)
{
  nghttp3_pq_free(a1 + 101);
  nghttp3_ksl_free((__int64)(a1 + 85));
  nghttp3_map_each(a1 + 78, (__int64 (__fastcall *)(_QWORD, __int64))sub_100467024, a1[6]);
  nghttp3_map_free((__int64)(a1 + 78));
  return sub_10046703C(a1);
}
