// _luaO_arith @ 0x10042f394
void __fastcall luaO_arith(__int64 a1, __int64 a2, _QWORD *a3, double *a4, __int64 a5)
{
  double v10; // x3
  int v11; // w8
  double *v12; // x24
  int v13; // w8
  __int64 v14; // x0
  double *v15; // x24
  double v16; // [xsp+0h] [xbp-40h] BYREF
  double v17; // [xsp+8h] [xbp-38h] BYREF

  if ( (unsigned int)a2 > 0xD )
    goto LABEL_17;
  if ( ((1 << a2) & 0x2F80) == 0 )
  {
    if ( ((1 << a2) & 0x30) != 0 )
    {
      if ( *((_DWORD *)a3 + 2) == 3 )
      {
        v17 = *(double *)a3;
      }
      else if ( !(unsigned int)luaV_tonumber_(a3, &v17) )
      {
        goto LABEL_32;
      }
      if ( *((_DWORD *)a4 + 2) == 3 )
      {
        v12 = a4;
      }
      else
      {
        v12 = &v16;
        if ( !(unsigned int)luaV_tonumber_(a4, &v16) )
          goto LABEL_32;
      }
      *(double *)a5 = sub_10042F678(a2, v17, *v12);
      v11 = 3;
      goto LABEL_31;
    }
LABEL_17:
    v13 = *((_DWORD *)a3 + 2);
    if ( v13 == 3 )
    {
      v17 = *(double *)a3;
    }
    else
    {
      if ( v13 == 19 && *((_DWORD *)a4 + 2) == 19 )
      {
        v14 = sub_10042F59C(a1, a2, *a3, *(_QWORD *)a4);
        v11 = 19;
        goto LABEL_30;
      }
      if ( !(unsigned int)luaV_tonumber_(a3, &v17) )
        goto LABEL_32;
    }
    if ( *((_DWORD *)a4 + 2) == 3 )
    {
      v15 = a4;
    }
    else
    {
      v15 = &v16;
      if ( !(unsigned int)luaV_tonumber_(a4, &v16) )
        goto LABEL_32;
    }
    v14 = sub_10042F678(a2, v17, *v15);
    v11 = 3;
LABEL_30:
    *(_QWORD *)a5 = v14;
    goto LABEL_31;
  }
  if ( *((_DWORD *)a3 + 2) == 19 )
  {
    v17 = *(double *)a3;
  }
  else if ( !(unsigned int)luaV_tointeger(a3, &v17, 0) )
  {
    goto LABEL_32;
  }
  if ( *((_DWORD *)a4 + 2) == 19 )
  {
    v10 = *a4;
    v16 = *a4;
LABEL_13:
    *(_QWORD *)a5 = sub_10042F59C(a1, a2, *(_QWORD *)&v17, *(_QWORD *)&v10);
    v11 = 19;
LABEL_31:
    *(_DWORD *)(a5 + 8) = v11;
    return;
  }
  if ( (unsigned int)luaV_tointeger(a4, &v16, 0) )
  {
    v10 = v16;
    goto LABEL_13;
  }
LABEL_32:
  luaT_trybinTM(a1, a3, a4, a5, (unsigned int)(a2 + 6));
}
