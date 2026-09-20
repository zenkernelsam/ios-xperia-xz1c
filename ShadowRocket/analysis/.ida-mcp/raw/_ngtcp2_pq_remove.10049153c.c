// _ngtcp2_pq_remove @ 0x10049153c
__int64 __fastcall ngtcp2_pq_remove(__int64 result, _QWORD *a2)
{
  __int64 v2; // x8
  __int64 v3; // x19
  __int64 v4; // x10
  __int64 v6; // x9

  v2 = *a2;
  if ( *(_QWORD **)(*(_QWORD *)result + 8LL * *a2) != a2 )
    sub_10052B5E8();
  v3 = result;
  if ( !v2 )
    return ngtcp2_pq_pop(result, (__int64)a2);
  v4 = *(_QWORD *)(result + 16) - 1LL;
  if ( v2 == v4 )
  {
    *(_QWORD *)(result + 16) = v2;
  }
  else
  {
    *(_QWORD *)(*(_QWORD *)result + 8 * v2) = *(_QWORD *)(*(_QWORD *)result + 8 * v4);
    v6 = *(_QWORD *)result;
    **(_QWORD **)(*(_QWORD *)result + 8 * v2) = v2;
    *(_QWORD *)(result + 16) = v4;
    if ( (*(unsigned int (__fastcall **)(_QWORD *, _QWORD))(result + 32))(a2, *(_QWORD *)(v6 + 8LL * *a2)) )
      return sub_100458A9C(v3, *a2);
    else
      return sub_1004589D0(v3);
  }
  return result;
}
