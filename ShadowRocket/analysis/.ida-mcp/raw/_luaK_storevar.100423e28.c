// _luaK_storevar @ 0x100423e28
__int64 __fastcall luaK_storevar(__int64 result, int *a2, int *a3)
{
  __int64 v4; // x19
  int v5; // w8
  int v6; // w8
  __int64 v7; // x1
  int v8; // w22
  int v9; // w8

  v4 = result;
  v5 = *a2;
  if ( *a2 == 10 )
  {
    if ( *((_BYTE *)a2 + 11) == 8 )
      v8 = 10;
    else
      v8 = 8;
    v7 = v8
       | (*((unsigned __int8 *)a2 + 10) << 6)
       | (*((unsigned __int16 *)a2 + 4) << 23)
       | ((unsigned int)luaK_exp2RK(result, a3) << 14);
    goto LABEL_14;
  }
  if ( v5 == 9 )
  {
    v7 = ((unsigned int)luaK_exp2anyreg(result, a3) << 6) | (a2[2] << 23) | 9;
LABEL_14:
    result = sub_100423464(v4, v7);
    goto LABEL_15;
  }
  if ( v5 == 8 )
  {
    if ( *a3 == 7 )
    {
      v6 = a3[2];
      if ( (v6 & 0x100) == 0 && v6 >= *(unsigned __int8 *)(result + 58) )
        --*(_BYTE *)(result + 60);
    }
    return sub_100423AE8(result, a3, (unsigned int)a2[2]);
  }
LABEL_15:
  if ( *a3 == 7 )
  {
    v9 = a3[2];
    if ( (v9 & 0x100) == 0 && v9 >= *(unsigned __int8 *)(v4 + 58) )
      --*(_BYTE *)(v4 + 60);
  }
  return result;
}
