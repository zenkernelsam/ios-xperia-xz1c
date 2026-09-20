// _luaV_lessequal @ 0x10043aeb4
__int64 __fastcall luaV_lessequal(__int64 a1, _DWORD *a2, _DWORD *a3)
{
  int v6; // w8
  int v7; // w9
  __int64 v8; // x8
  __int64 v9; // x9
  __int64 result; // x0
  int v11; // w0
  double v12; // d0
  double v13; // d0
  __int64 v14; // x8
  _BOOL4 v15; // w8
  __int64 v16; // x0
  __int64 v17; // x1
  __int64 v18; // x2

  v6 = a2[2];
  if ( (v6 & 0xF) == 4 )
  {
    if ( (a3[2] & 0xF) == 4 )
      return (int)sub_10043AE08(*(_QWORD *)a2, *(_QWORD *)a3) < 1;
    goto LABEL_10;
  }
  if ( (v6 & 0xF) != 3 || (v7 = a3[2], (v7 & 0xF) != 3) )
  {
LABEL_10:
    result = luaT_callorderTM(a1, a2, a3, 0x15u);
    if ( (result & 0x80000000) != 0 )
    {
      *(_BYTE *)(*(_QWORD *)(a1 + 32) + 66LL) |= 0x80u;
      v11 = luaT_callorderTM(a1, a3, a2, 0x14u);
      *(_BYTE *)(*(_QWORD *)(a1 + 32) + 66LL) ^= 0x80u;
      if ( v11 < 0 )
      {
        v16 = luaG_ordererror(a1, (__int64)a2, (__int64)a3);
        return luaV_equalobj(v16, v17, v18);
      }
      else
      {
        return v11 == 0;
      }
    }
    return result;
  }
  if ( v6 == 19 )
  {
    v8 = *(_QWORD *)a2;
    if ( v7 == 19 )
    {
      v9 = *(_QWORD *)a3;
      return v8 <= v9;
    }
    v13 = *(double *)a3;
    if ( (unsigned __int64)(v8 + 0x20000000000000LL) >= 0x40000000000001LL )
    {
      if ( v13 >= 9.22337204e18 )
      {
        return 1;
      }
      else
      {
        if ( v13 >= -9.22337204e18 )
        {
          v9 = (__int64)v13;
          return v8 <= v9;
        }
        return 0;
      }
    }
    else
    {
      return v13 >= (double)v8;
    }
  }
  else
  {
    v12 = *(double *)a2;
    if ( v7 == 3 )
    {
      return v12 <= *(double *)a3;
    }
    else
    {
      v14 = *(_QWORD *)a3;
      if ( (unsigned __int64)(*(_QWORD *)a3 + 0x20000000000000LL) >= 0x40000000000001LL )
      {
        if ( v12 >= 9.22337204e18 )
          v15 = 1;
        else
          v15 = v12 > -9.22337204e18 && v14 < (__int64)v12;
      }
      else
      {
        v15 = v12 > (double)v14;
      }
      return !v15;
    }
  }
}
