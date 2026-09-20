// _nghttp3_ksl_remove_hint @ 0x100465c40
__int64 __fastcall nghttp3_ksl_remove_hint(__int64 a1, _QWORD *a2, __int64 *a3, __int64 a4)
{
  __int64 v4; // x8
  __int64 v8; // x20
  __int64 v10; // x8

  v4 = *(_QWORD *)(a1 + 64);
  if ( !v4 )
    sub_100526728();
  v8 = *a3;
  if ( *a3 != v4 && *(_DWORD *)(v8 + 280) == 16 )
    return nghttp3_ksl_remove(a1, a2, a4);
  sub_1004660FC(a1, v8, a3[1]);
  --*(_QWORD *)(a1 + 104);
  if ( a2 )
  {
    v10 = a3[1];
    if ( v10 == *(_DWORD *)(v8 + 280) && *(_QWORD *)v8 )
    {
      *a2 = *(_QWORD *)v8;
      a2[1] = 0;
    }
    else
    {
      *a2 = v8;
      a2[1] = v10;
    }
  }
  return 0;
}
