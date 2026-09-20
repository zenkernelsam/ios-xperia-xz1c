// _ngtcp2_rob_remove_prefix @ 0x1004942f8
__n128 __fastcall ngtcp2_rob_remove_prefix(__int64 a1, unsigned __int64 a2)
{
  _QWORD *v4; // x0
  __int64 v5; // x1
  __n128 result; // q0
  _QWORD *v7; // x0
  __int64 v8; // x1
  __int64 v9; // x21
  _QWORD v10[2]; // [xsp+0h] [xbp-60h] BYREF
  _QWORD *v11; // [xsp+10h] [xbp-50h] BYREF
  __int64 i; // [xsp+18h] [xbp-48h]
  __n128 v13; // [xsp+20h] [xbp-40h] BYREF
  __n128 v14; // [xsp+30h] [xbp-30h] BYREF

  v4 = ngtcp2_ksl_begin(a1);
  v11 = v4;
  for ( i = v5; v5 != *((_DWORD *)v4 + 70) || *v4; v5 = i )
  {
    result = *(__n128 *)(v4[34] + v5 * *((unsigned __int16 *)v4 + 142));
    v14 = result;
    if ( result.n128_u64[0] >= a2 )
      break;
    if ( v14.n128_u64[1] > a2 )
    {
      v10[0] = a2;
      v10[1] = v14.n128_u64[1];
      ngtcp2_ksl_update_key(a1, (unsigned __int64)&v14, v10);
      break;
    }
    ngtcp2_ksl_remove_hint(a1, &v11, (__int64 *)&v11, (__int64)&v14);
    v4 = v11;
  }
  if ( !*(_DWORD *)(a1 + 272) )
  {
    v7 = ngtcp2_ksl_begin(a1 + 128);
    v11 = v7;
    for ( i = v8; v8 != *((_DWORD *)v7 + 70) || *v7; v8 = i )
    {
      result = *(__n128 *)(v7[34] + v8 * *((unsigned __int16 *)v7 + 142));
      v13 = result;
      if ( result.n128_u64[1] > a2 )
        break;
      v9 = v7[v8 + 2];
      ngtcp2_ksl_remove_hint(a1 + 128, &v11, (__int64 *)&v11, (__int64)&v13);
      ngtcp2_mem_free(*(_QWORD *)(a1 + 256), v9);
      v7 = v11;
    }
  }
  return result;
}
