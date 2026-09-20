// _nghttp3_qpack_encoder_unblock_stream @ 0x100469eb8
__int64 __fastcall nghttp3_qpack_encoder_unblock_stream(__int64 a1, __int64 *a2)
{
  __int64 v4; // x0
  __int64 v5; // x9
  __int64 v6; // x0
  __int64 v7; // x1
  __int64 v9[2]; // [xsp+0h] [xbp-30h] BYREF
  _QWORD v10[2]; // [xsp+10h] [xbp-20h] BYREF

  v4 = nghttp3_pq_top(a2 + 7, (__int64)a2);
  v5 = *a2;
  v10[0] = *(_QWORD *)(v4 + 16);
  v10[1] = v5;
  v6 = nghttp3_ksl_lower_bound(a1 + 680, (__int64)v10);
  v9[0] = v6;
  v9[1] = v7;
  if ( v7 == *(_DWORD *)(v6 + 280) && !*(_QWORD *)v6 )
    sub_100526DE0(v6, v7);
  if ( *(__int64 **)(v6 + 8 * v7 + 16) != a2 )
    sub_100526DB8(v6, v7);
  return nghttp3_ksl_remove_hint(a1 + 680, 0, v9, (__int64)v10);
}
