// _ngtcp2_rob_push @ 0x100493fc4
__int64 __fastcall ngtcp2_rob_push(__int64 a1, unsigned __int64 a2, __int64 a3, __int64 a4)
{
  _QWORD *v5; // x0
  __int64 v6; // x1
  __int64 v7; // x19
  __int64 v8; // x1
  __int64 v9; // x0
  __int64 v10; // x23
  int v11; // w0
  __int64 v12; // x8
  _DWORD *v14; // [xsp+0h] [xbp-90h] BYREF
  __int64 v15; // [xsp+8h] [xbp-88h]
  unsigned __int64 v16[2]; // [xsp+10h] [xbp-80h] BYREF
  _QWORD v17[2]; // [xsp+20h] [xbp-70h] BYREF
  _QWORD v18[2]; // [xsp+30h] [xbp-60h] BYREF
  __int64 v19[2]; // [xsp+40h] [xbp-50h] BYREF
  __int128 v20; // [xsp+50h] [xbp-40h] BYREF

  v16[0] = a2;
  v16[1] = a4 + a2;
  v5 = ngtcp2_ksl_lower_bound_search(
         a1,
         (__int64)v16,
         (__int64 (__fastcall *)(__int64, __int64, __int64))ngtcp2_ksl_range_exclusive_search);
  v7 = 0;
  v14 = v5;
  v15 = v6;
  while ( v6 != *((_DWORD *)v5 + 70) || *v5 )
  {
    v20 = *(_OWORD *)(v5[34] + v6 * *((unsigned __int16 *)v5 + 142));
    v19[0] = ngtcp2_range_intersect(v16, (unsigned __int64 *)&v20);
    v19[1] = v8;
    v9 = ngtcp2_range_len(v19);
    if ( !v9 )
      break;
    v10 = v9;
    if ( ngtcp2_range_eq(&v20, v19) )
    {
      ngtcp2_ksl_remove_hint(a1, &v14, (__int64 *)&v14, (__int64)&v20);
      v11 = sub_10049417C(a1);
      if ( v11 )
        return v11;
      v5 = v14;
      v6 = v15;
    }
    else
    {
      ngtcp2_range_cut(v18, v17, &v20, v19);
      if ( ngtcp2_range_len(v18) )
      {
        ngtcp2_ksl_update_key(a1, (unsigned __int64)&v20, v18);
        if ( ngtcp2_range_len(v17) )
        {
          v11 = ngtcp2_ksl_insert(a1, (__int64 *)&v14, v17, 0);
          if ( v11 )
            return v11;
        }
      }
      else if ( ngtcp2_range_len(v17) )
      {
        ngtcp2_ksl_update_key(a1, (unsigned __int64)&v20, v17);
      }
      v11 = sub_10049417C(a1);
      if ( v11 )
        return v11;
      v5 = v14;
      v6 = v15 + 1;
      v15 = v6;
      if ( v6 == v14[70] )
      {
        v12 = *(_QWORD *)v14;
        if ( *(_QWORD *)v14 )
        {
          v6 = 0;
          v14 = *(_DWORD **)v14;
          v15 = 0;
          v5 = (_QWORD *)v12;
        }
      }
    }
    v7 += v10;
  }
  return v7;
}
