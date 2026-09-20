// _onig_foreach_name @ 0x1003e3b60
__int64 __fastcall onig_foreach_name(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 result; // x0
  __int64 v5; // x8
  _QWORD v6[3]; // [xsp+8h] [xbp-28h] BYREF
  unsigned int v7; // [xsp+20h] [xbp-10h]
  __int64 v8; // [xsp+28h] [xbp-8h]

  result = *(_QWORD *)(a1 + 128);
  v7 = 0;
  if ( result )
  {
    v6[0] = a2;
    v6[1] = a1;
    v5 = *(_QWORD *)(a1 + 96);
    v6[2] = a3;
    v8 = v5;
    onig_st_foreach(result, sub_1003E3BAC, v6);
    return v7;
  }
  return result;
}
