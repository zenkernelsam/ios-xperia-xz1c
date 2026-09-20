// _ngtcp2_dcidtr_retire_active_dcid @ 0x100486f54
__int64 __fastcall ngtcp2_dcidtr_retire_active_dcid(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 (__fastcall *a4)(__int64, __int64),
        __int64 a5)
{
  __int64 v10; // x0
  __int64 result; // x0
  __int64 *v12; // x22
  __int64 v13; // x8
  __int64 v14; // x9
  unsigned __int64 v15; // x10
  __int64 i; // x11

  if ( !*(_QWORD *)(a2 + 8) )
    sub_10052A5D0();
  if ( !(unsigned int)ngtcp2_ringbuf_full(a1 + 2496)
    || (v10 = ngtcp2_ringbuf_get(a1 + 2496, 0), result = a4(v10, a5), !(_DWORD)result) )
  {
    v12 = (__int64 *)ngtcp2_ringbuf_push_back(a1 + 2496);
    ngtcp2_dcid_copy((__int64)v12, a2);
    v12[17] = a3;
    v13 = *v12;
    v14 = a1 + 2944;
    v15 = *(_QWORD *)(a1 + 3072);
    if ( v15 )
    {
      for ( i = 0; i != v15; ++i )
      {
        if ( *(_QWORD *)(v14 + 8 * i) == v13 )
          return 0;
      }
      if ( v15 <= 0xF )
        goto LABEL_10;
      return 4294967086LL;
    }
    else
    {
LABEL_10:
      *(_QWORD *)(a1 + 3072) = v15 + 1;
      *(_QWORD *)(v14 + 8 * v15) = v13;
      return 0;
    }
  }
  return result;
}
