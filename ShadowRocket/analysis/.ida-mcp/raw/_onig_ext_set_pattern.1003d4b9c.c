// _onig_ext_set_pattern @ 0x1003d4b9c
__int64 __fastcall onig_ext_set_pattern(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 *v6; // x21
  __int64 *v7; // x0
  __int64 v8; // x0

  v6 = *(__int64 **)(a1 + 448);
  if ( !v6 )
  {
    v7 = (__int64 *)calloc(1u, 0x28u);
    if ( !v7 )
      return 4294967291LL;
    v6 = v7;
    *(_QWORD *)(a1 + 448) = v7;
  }
  v8 = onigenc_strdup(*(_QWORD *)(a1 + 96), a2, a3);
  if ( v8 )
  {
    *v6 = v8;
    v6[1] = v8 + a3 - a2;
    return 0;
  }
  return 4294967291LL;
}
