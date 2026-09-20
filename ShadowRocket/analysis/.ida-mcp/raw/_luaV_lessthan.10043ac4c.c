// _luaV_lessthan @ 0x10043ac4c
__int64 __fastcall luaV_lessthan(__int64 a1, _DWORD *a2, _DWORD *a3)
{
  int v6; // w8
  int v7; // w9
  __int64 v8; // x8
  __int64 v9; // x9
  __int64 result; // x0
  double v11; // d0
  double v12; // d0
  __int64 v13; // x8
  _BOOL4 v14; // w8
  __int64 v15; // x0
  __int64 v16; // x1

  v6 = a2[2];
  if ( (v6 & 0xF) == 4 )
  {
    if ( (a3[2] & 0xF) == 4 )
      return (unsigned int)sub_10043AE08(*(_QWORD *)a2, *(_QWORD *)a3) >> 31;
    goto LABEL_10;
  }
  if ( (v6 & 0xF) != 3 || (v7 = a3[2], (v7 & 0xF) != 3) )
  {
LABEL_10:
    result = luaT_callorderTM(a1, a2, a3, 0x14u);
    if ( (result & 0x80000000) != 0 )
    {
      v15 = luaG_ordererror(a1, (__int64)a2, (__int64)a3);
      return sub_10043AE08(v15, v16);
    }
    return result;
  }
  if ( v6 == 19 )
  {
    v8 = *(_QWORD *)a2;
    if ( v7 == 19 )
    {
      v9 = *(_QWORD *)a3;
      return v8 < v9;
    }
    v12 = *(double *)a3;
    if ( (unsigned __int64)(v8 + 0x20000000000000LL) >= 0x40000000000001LL )
    {
      if ( v12 >= 9.22337204e18 )
      {
        return 1;
      }
      else
      {
        if ( v12 > -9.22337204e18 )
        {
          v9 = (__int64)v12;
          return v8 < v9;
        }
        return 0;
      }
    }
    else
    {
      return v12 > (double)v8;
    }
  }
  else
  {
    v11 = *(double *)a2;
    if ( v7 == 3 )
    {
      return v11 < *(double *)a3;
    }
    else
    {
      v13 = *(_QWORD *)a3;
      if ( (unsigned __int64)(*(_QWORD *)a3 + 0x20000000000000LL) >= 0x40000000000001LL )
      {
        if ( v11 >= 9.22337204e18 )
          v14 = 1;
        else
          v14 = v11 >= -9.22337204e18 && v13 <= (__int64)v11;
      }
      else
      {
        v14 = v11 >= (double)v13;
      }
      return !v14;
    }
  }
}
