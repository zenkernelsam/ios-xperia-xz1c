// _ngtcp2_rob_pop @ 0x1004944f0
_QWORD *__fastcall ngtcp2_rob_pop(_QWORD *result, __int64 a2, __int64 a3)
{
  _QWORD *v5; // x19
  __int64 v6; // x1
  __int64 v7; // x22
  __int128 v8; // [xsp+0h] [xbp-40h] BYREF
  __int64 v9[2]; // [xsp+10h] [xbp-30h] BYREF

  if ( !*((_DWORD *)result + 68) )
  {
    v5 = result;
    result = ngtcp2_ksl_begin((__int64)(result + 16));
    v9[0] = (__int64)result;
    v9[1] = v6;
    v8 = *(_OWORD *)(result[34] + v6 * *((unsigned __int16 *)result + 142));
    v7 = result[v6 + 2];
    if ( !v7 )
      sub_10052B7C8(result);
    if ( (unsigned __int64)(a3 + a2) >= *((_QWORD *)&v8 + 1) )
    {
      ngtcp2_ksl_remove_hint((__int64)(v5 + 16), 0, v9, (__int64)&v8);
      return (_QWORD *)ngtcp2_mem_free(v5[32], v7);
    }
  }
  return result;
}
