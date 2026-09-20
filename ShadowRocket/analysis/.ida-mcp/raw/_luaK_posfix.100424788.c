// _luaK_posfix @ 0x100424788
__n128 __fastcall luaK_posfix(__int64 a1, int a2, _DWORD *a3, int *a4, __int64 a5)
{
  unsigned __int8 *v7; // x21
  __int64 v9; // x1
  __n128 result; // q0
  __int64 v11; // x1
  __int64 v12; // x2
  int v13; // w2
  int *v14; // x1
  __int64 v15; // x8
  __int64 v16; // x9
  int v17; // w10
  int v18; // w11

  v7 = (unsigned __int8 *)a1;
  if ( a2 <= 12 )
  {
    if ( (unsigned int)a2 < 0xC )
    {
      v9 = (unsigned int)(a2 + 13);
LABEL_4:
      sub_100424420(a1, v9, a3, a4, a5);
      return result;
    }
    if ( a2 == 12 )
    {
      luaK_exp2val(a1, a4);
      if ( *a4 != 12
        || (v15 = *(_QWORD *)(*(_QWORD *)v7 + 56LL), v16 = a4[2], v17 = *(_DWORD *)(v15 + 4 * v16), (v17 & 0x3F) != 0x1D) )
      {
        luaK_exp2nextreg((__int64)v7, a4);
        a1 = (__int64)v7;
        v9 = 29;
        goto LABEL_4;
      }
      if ( *a3 == 7 )
      {
        v18 = a3[2];
        if ( (v18 & 0x100) == 0 && v18 >= v7[58] )
        {
          --v7[60];
          v16 = a4[2];
          v17 = *(_DWORD *)(v15 + 4 * v16);
        }
      }
      *(_DWORD *)(v15 + 4 * v16) = v17 & 0x7FFFFF | ((unsigned __int16)a3[2] << 23);
      *a3 = 12;
      a3[2] = a4[2];
    }
    return result;
  }
  if ( a2 < 16 )
  {
    v11 = (unsigned int)(a2 + 18);
    v12 = 1;
    goto LABEL_9;
  }
  if ( (unsigned int)(a2 - 16) < 3 )
  {
    v11 = (unsigned int)(a2 + 15);
    v12 = 0;
LABEL_9:
    sub_100424928(a1, v11, v12, a3, a4);
    return result;
  }
  if ( a2 == 20 )
  {
    luaK_dischargevars(a1, a4);
    v13 = a3[4];
    v14 = a4 + 4;
  }
  else
  {
    if ( a2 != 19 )
      return result;
    luaK_dischargevars(a1, a4);
    v13 = a3[5];
    v14 = a4 + 5;
  }
  luaK_concat((__int64)v7, v14, v13);
  result = *(__n128 *)a4;
  *((_QWORD *)a3 + 2) = *((_QWORD *)a4 + 2);
  *(__n128 *)a3 = result;
  return result;
}
