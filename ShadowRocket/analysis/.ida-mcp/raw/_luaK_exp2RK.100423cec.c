// _luaK_exp2RK @ 0x100423cec
__int64 __fastcall luaK_exp2RK(__int64 a1, int *a2)
{
  int v4; // w8
  __int64 *v5; // x2
  int v6; // w0
  __int64 *v7; // x2
  __int64 v9; // [xsp+0h] [xbp-30h] BYREF
  int v10; // [xsp+8h] [xbp-28h]
  __int64 v11; // [xsp+10h] [xbp-20h] BYREF
  int v12; // [xsp+18h] [xbp-18h]

  luaK_exp2val(a1, a2);
  v4 = *a2;
  if ( *a2 <= 3 )
  {
    if ( (unsigned int)(v4 - 1) < 3 && *(int *)(a1 + 44) <= 255 )
    {
      if ( v4 == 1 )
      {
        v10 = 0;
        v11 = *(_QWORD *)(*(_QWORD *)(a1 + 16) + 80LL);
        v12 = 69;
        v5 = &v9;
      }
      else
      {
        LODWORD(v11) = v4 == 2;
        v12 = 1;
        v5 = &v11;
      }
      v6 = sub_100423668(a1, &v11, v5);
      a2[2] = v6;
      *a2 = 4;
      return v6 | 0x100u;
    }
    return luaK_exp2anyreg(a1, a2);
  }
  if ( v4 == 6 )
  {
    v11 = *((_QWORD *)a2 + 1);
    v12 = 2;
    v9 = v11;
    v10 = 19;
    v7 = &v9;
LABEL_12:
    v6 = sub_100423668(a1, &v11, v7);
    a2[2] = v6;
    *a2 = 4;
    goto LABEL_13;
  }
  if ( v4 == 5 )
  {
    v11 = *((_QWORD *)a2 + 1);
    v12 = 3;
    v7 = &v11;
    goto LABEL_12;
  }
  if ( v4 != 4 )
    return luaK_exp2anyreg(a1, a2);
  v6 = a2[2];
LABEL_13:
  if ( v6 > 255 )
    return luaK_exp2anyreg(a1, a2);
  return v6 | 0x100u;
}
