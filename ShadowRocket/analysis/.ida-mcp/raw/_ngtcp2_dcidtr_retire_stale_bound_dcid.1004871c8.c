// _ngtcp2_dcidtr_retire_stale_bound_dcid @ 0x1004871c8
__int64 __fastcall ngtcp2_dcidtr_retire_stale_bound_dcid(
        __int64 a1,
        __int64 a2,
        unsigned __int64 a3,
        __int64 a4,
        __int64 a5)
{
  unsigned __int64 v10; // x24
  unsigned __int64 v11; // x25
  __int64 v12; // x0
  unsigned __int64 v13; // x8
  __int64 result; // x0
  __n128 v16; // q0

  if ( *(_QWORD *)(a1 + 1688) )
  {
    v10 = 0;
    v11 = ~a2;
    do
    {
      while ( 1 )
      {
        v12 = ngtcp2_ringbuf_get(a1 + 1648, v10);
        if ( !*(_QWORD *)(v12 + 8) )
          sub_10052A5F8();
        v13 = *(_QWORD *)(v12 + 144);
        if ( v13 == -1 )
          break;
        if ( v13 < v11 && v13 + a2 <= a3 )
          break;
        result = 0;
        if ( ++v10 >= *(_QWORD *)(a1 + 1688) )
          return result;
      }
      result = sub_100486C48(a1, v12, a4, a5);
      if ( (_DWORD)result )
        return result;
      sub_100487154(a1 + 1648, v10, v16);
    }
    while ( v10 < *(_QWORD *)(a1 + 1688) );
  }
  return 0;
}
