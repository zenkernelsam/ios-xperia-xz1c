// _nghttp3_qpack_encoder_unblock @ 0x100469f44
__int64 __fastcall nghttp3_qpack_encoder_unblock(__int64 a1, unsigned __int64 a2)
{
  __int64 result; // x0
  __int64 v4; // x1
  __int64 v5; // [xsp+0h] [xbp-30h] BYREF
  __int64 v6; // [xsp+8h] [xbp-28h]
  __int128 v7; // [xsp+10h] [xbp-20h] BYREF

  v7 = a2;
  result = nghttp3_ksl_lower_bound(a1 + 680, (__int64)&v7);
  v5 = result;
  v6 = v4;
  while ( v4 != *(_DWORD *)(result + 280) || *(_QWORD *)result )
  {
    v7 = *(_OWORD *)(*(_QWORD *)(result + 272) + v4 * *(unsigned __int16 *)(result + 284));
    nghttp3_ksl_remove_hint(a1 + 680, &v5, &v5, (__int64)&v7);
    result = v5;
    v4 = v6;
  }
  return result;
}
