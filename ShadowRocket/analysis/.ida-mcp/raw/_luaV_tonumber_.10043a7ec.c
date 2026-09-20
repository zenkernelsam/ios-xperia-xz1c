// _luaV_tonumber_ @ 0x10043a7ec
__int64 __fastcall luaV_tonumber_(_DWORD *a1, double *a2)
{
  double v4; // d0
  __int64 v6; // x0
  __int64 v7; // x8
  __int64 v8; // x8
  __int64 v9; // [xsp+0h] [xbp-20h] BYREF
  int v10; // [xsp+8h] [xbp-18h]

  if ( a1[2] == 19 )
  {
    v4 = (double)*(__int64 *)a1;
LABEL_3:
    *a2 = v4;
    return 1;
  }
  if ( (a1[2] & 0xF) == 4 )
  {
    v6 = luaO_str2num((char *)(*(_QWORD *)a1 + 24LL), (__int64)&v9);
    v7 = *(_QWORD *)a1;
    v8 = *(_BYTE *)(*(_QWORD *)a1 + 8LL) == 4 ? *(unsigned __int8 *)(v7 + 11) : *(_QWORD *)(v7 + 16);
    if ( v6 == v8 + 1 )
    {
      v4 = (double)v9;
      if ( v10 != 19 )
        v4 = *(double *)&v9;
      goto LABEL_3;
    }
  }
  return 0;
}
