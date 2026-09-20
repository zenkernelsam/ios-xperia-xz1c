// _onig_name_to_group_numbers @ 0x1003e3c80
__int64 __fastcall onig_name_to_group_numbers(__int64 a1, __int64 a2, __int64 a3, _QWORD *a4)
{
  __int64 v4; // x0
  __int64 result; // x0
  __int64 v7; // x8
  __int64 v8; // [xsp+8h] [xbp-28h] BYREF
  _QWORD v9[2]; // [xsp+10h] [xbp-20h] BYREF

  v4 = *(_QWORD *)(a1 + 128);
  v8 = 0;
  if ( !v4 )
    return 4294967079LL;
  v9[0] = a2;
  v9[1] = a3;
  onig_st_lookup(v4, v9, &v8);
  if ( !v8 )
    return 4294967079LL;
  result = *(unsigned int *)(v8 + 12);
  if ( (_DWORD)result )
  {
    if ( (_DWORD)result == 1 )
      v7 = v8 + 20;
    else
      v7 = *(_QWORD *)(v8 + 24);
    *a4 = v7;
  }
  return result;
}
