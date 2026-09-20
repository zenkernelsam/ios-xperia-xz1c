// _luaK_prefix @ 0x1004242c4
__int64 __fastcall luaK_prefix(__int64 result, unsigned int a2, int32x2_t *a3, __int64 a4)
{
  __int64 v5; // x20
  __int64 v6; // x2
  int v7; // w8
  int v8; // w8
  int v9; // w8
  int32x2_t v10; // d0
  int v11; // [xsp+8h] [xbp-28h] BYREF
  __int64 v12; // [xsp+10h] [xbp-20h]
  __int64 v13; // [xsp+18h] [xbp-18h]

  v5 = result;
  v13 = -1;
  v11 = 6;
  v12 = 0;
  if ( a2 >= 2 )
  {
    if ( a2 != 2 )
    {
      if ( a2 != 3 )
        return result;
      return sub_100424420(result, a2 + 25, a3, &v11, a4);
    }
    luaK_dischargevars(result, (int *)a3);
    v7 = a3->i32[0];
    if ( a3->i32[0] > 3 )
    {
      if ( v7 >= 7 )
      {
        switch ( v7 )
        {
          case 7:
            goto LABEL_11;
          case 11:
            sub_1004240BC(v5, a3, v6);
            break;
          case 12:
LABEL_11:
            sub_100424D44(v5, a3);
            if ( a3->i32[0] == 7 )
            {
              v8 = a3[1].i32[0];
              if ( (v8 & 0x100) == 0 && v8 >= *(unsigned __int8 *)(v5 + 58) )
                --*(_BYTE *)(v5 + 60);
            }
            a3[1].i32[0] = sub_100423464(v5, (a3[1].i32[0] << 23) | 0x1Bu);
            v9 = 12;
            goto LABEL_21;
        }
LABEL_22:
        v10 = a3[2];
        a3[2] = vrev64_s32(v10);
        sub_100424D98(v5, v10.u32[0]);
        return sub_100424D98(v5, a3[2].u32[0]);
      }
      goto LABEL_20;
    }
    if ( v7 != 1 )
    {
      if ( v7 == 2 )
      {
LABEL_20:
        v9 = 3;
        goto LABEL_21;
      }
      if ( v7 != 3 )
        goto LABEL_22;
    }
    v9 = 2;
LABEL_21:
    a3->i32[0] = v9;
    goto LABEL_22;
  }
  return sub_100424420(result, a2 + 25, a3, &v11, a4);
}
