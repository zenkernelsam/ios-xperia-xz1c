// _luaK_dischargevars @ 0x100423988
__int64 __fastcall luaK_dischargevars(__int64 result, int *a2)
{
  int v3; // w8
  int v4; // w8
  int v5; // w8
  int v6; // w8
  __int64 v7; // x1

  v3 = *a2;
  if ( *a2 > 12 )
  {
    if ( (unsigned int)(v3 - 13) < 2 )
      return luaK_setoneret(result, a2);
  }
  else
  {
    if ( v3 == 8 )
    {
      v6 = 7;
    }
    else
    {
      if ( v3 == 9 )
      {
        v7 = (a2[2] << 23) | 5u;
      }
      else
      {
        if ( v3 != 10 )
          return result;
        v4 = *((__int16 *)a2 + 4);
        if ( (v4 & 0x100) == 0 && *(unsigned __int8 *)(result + 58) <= v4 )
          --*(_BYTE *)(result + 60);
        if ( *((_BYTE *)a2 + 11) == 8 )
        {
          if ( *(unsigned __int8 *)(result + 58) <= (unsigned int)*((unsigned __int8 *)a2 + 10) )
            --*(_BYTE *)(result + 60);
          v5 = 7;
        }
        else
        {
          v5 = 6;
        }
        v7 = v5 | (*((unsigned __int8 *)a2 + 10) << 23) | (unsigned int)(*((__int16 *)a2 + 4) << 14);
      }
      result = sub_100423464(result, v7);
      a2[2] = result;
      v6 = 12;
    }
    *a2 = v6;
  }
  return result;
}
