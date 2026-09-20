// _nghttp3_gaptr_push @ 0x1004648e4
__int64 __fastcall nghttp3_gaptr_push(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v4; // x0
  __int64 v5; // x1
  __int64 v6; // x1
  __int64 result; // x0
  __int64 v8; // x8
  __int64 v9; // [xsp+0h] [xbp-70h] BYREF
  __int64 v10; // [xsp+8h] [xbp-68h]
  _QWORD v11[2]; // [xsp+10h] [xbp-60h] BYREF
  _BYTE v12[16]; // [xsp+20h] [xbp-50h] BYREF
  _BYTE v13[16]; // [xsp+30h] [xbp-40h] BYREF
  _QWORD v14[2]; // [xsp+40h] [xbp-30h] BYREF
  __int128 v15; // [xsp+50h] [xbp-20h] BYREF

  v11[0] = a2;
  v11[1] = a3 + a2;
  if ( nghttp3_ksl_len() || (result = nghttp3_ksl_insert(a1, 0, &unk_10066A3A0, 0), !(_DWORD)result) )
  {
    v4 = nghttp3_ksl_lower_bound_search(a1, v11, nghttp3_ksl_range_exclusive_search);
    v9 = v4;
    v10 = v5;
    while ( v5 != *(_DWORD *)(v4 + 280) || *(_QWORD *)v4 )
    {
      v15 = *(_OWORD *)(*(_QWORD *)(v4 + 272) + v5 * *(unsigned __int16 *)(v4 + 284));
      v14[0] = nghttp3_range_intersect(v11, &v15);
      v14[1] = v6;
      result = nghttp3_range_len(v14);
      if ( !result )
        return result;
      if ( (unsigned int)nghttp3_range_eq(&v15, v14) )
      {
        nghttp3_ksl_remove_hint(a1, &v9, &v9, &v15);
        v4 = v9;
        v5 = v10;
      }
      else
      {
        nghttp3_range_cut(v13, v12, &v15, v14);
        if ( nghttp3_range_len(v13) )
        {
          nghttp3_ksl_update_key(a1, &v15, v13);
          if ( nghttp3_range_len(v12) )
          {
            result = nghttp3_ksl_insert(a1, &v9, v12, 0);
            if ( (_DWORD)result )
              return result;
          }
        }
        else if ( nghttp3_range_len(v12) )
        {
          nghttp3_ksl_update_key(a1, &v15, v12);
        }
        v4 = v9;
        v5 = v10 + 1;
        v10 = v5;
        if ( v5 == *(_DWORD *)(v9 + 280) )
        {
          v8 = *(_QWORD *)v9;
          if ( *(_QWORD *)v9 )
          {
            v5 = 0;
            v9 = *(_QWORD *)v9;
            v10 = 0;
            v4 = v8;
          }
        }
      }
    }
    return 0;
  }
  return result;
}
