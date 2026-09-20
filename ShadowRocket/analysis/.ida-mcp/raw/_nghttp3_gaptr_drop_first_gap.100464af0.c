// _nghttp3_gaptr_drop_first_gap @ 0x100464af0
__int64 __fastcall nghttp3_gaptr_drop_first_gap(__int64 a1)
{
  __int64 result; // x0
  __int64 v3; // x0
  __int64 v4; // x1
  __int128 v5; // [xsp+0h] [xbp-30h] BYREF
  _QWORD v6[2]; // [xsp+10h] [xbp-20h] BYREF

  result = nghttp3_ksl_len();
  if ( result )
  {
    v3 = nghttp3_ksl_begin(a1);
    v6[0] = v3;
    v6[1] = v4;
    if ( v4 == *(_DWORD *)(v3 + 280) && !*(_QWORD *)v3 )
      sub_100526688();
    v5 = *(_OWORD *)(*(_QWORD *)(v3 + 272) + v4 * *(unsigned __int16 *)(v3 + 284));
    return nghttp3_ksl_remove_hint(a1, 0, v6, &v5);
  }
  return result;
}
