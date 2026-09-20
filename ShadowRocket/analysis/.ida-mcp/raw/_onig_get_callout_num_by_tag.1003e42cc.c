// _onig_get_callout_num_by_tag @ 0x1003e42cc
__int64 __fastcall onig_get_callout_num_by_tag(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v3; // x8
  __int64 v4; // x0
  unsigned int v6; // [xsp+8h] [xbp-18h] BYREF
  _QWORD v7[2]; // [xsp+10h] [xbp-10h] BYREF

  v3 = *(_QWORD *)(a1 + 448);
  if ( !v3 )
    return 4294967065LL;
  v4 = *(_QWORD *)(v3 + 16);
  if ( v4 && (v7[0] = a2, v7[1] = a3, (unsigned int)onig_st_lookup(v4, v7, &v6)) )
    return v6;
  else
    return 4294967065LL;
}
