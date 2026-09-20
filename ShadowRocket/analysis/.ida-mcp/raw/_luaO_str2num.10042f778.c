// _luaO_str2num @ 0x10042f778
__int64 __fastcall luaO_str2num(char *__s1, __int64 a2)
{
  char *v4; // x8
  int v5; // w11
  int v6; // t1
  int v7; // w9
  char v8; // w11
  int v9; // t1
  __int64 v10; // x10
  __int64 v11; // x10
  int v12; // w11
  int v13; // t1
  char v14; // w11
  int v15; // t1
  char *v16; // x8
  int v17; // w12
  int v18; // t1
  char v19; // w11
  __int64 v20; // x9
  double v21; // d0
  int v22; // w9
  __int64 v24; // x9
  char *v25; // x8
  int v26; // t1
  char *v27; // [xsp+8h] [xbp-28h] BYREF

  v4 = __s1;
  do
  {
    v6 = (unsigned __int8)*v4++;
    v5 = v6;
  }
  while ( (luai_ctype_[v6 + 1] & 8) != 0 );
  if ( v5 == 43 )
  {
    v7 = 1;
  }
  else
  {
    if ( v5 != 45 )
    {
      --v4;
      v7 = 1;
      goto LABEL_9;
    }
    v7 = 0;
  }
  v5 = (unsigned __int8)*v4;
LABEL_9:
  if ( v5 == 48 && ((unsigned __int8)v4[1] | 0x20) == 0x78 )
  {
    v9 = (unsigned __int8)v4[2];
    v4 += 2;
    v8 = v9;
    if ( (luai_ctype_[v9 + 1] & 0x10) != 0 )
    {
      v10 = 0;
      do
      {
        v11 = 16 * v10;
        if ( (luai_ctype_[v8 + 1] & 2) != 0 )
          v12 = v8 - 48;
        else
          v12 = (v8 | 0x20) - 87;
        v10 = v11 + v12;
        v13 = (unsigned __int8)*++v4;
        v8 = v13;
      }
      while ( (luai_ctype_[v13 + 1] & 0x10) != 0 );
      goto LABEL_22;
    }
  }
  else if ( (luai_ctype_[v5 + 1] & 2) != 0 )
  {
    v10 = 0;
    do
    {
      v10 = 10 * v10 + (char)v5 - 48;
      v15 = (unsigned __int8)*++v4;
      LOBYTE(v5) = v15;
    }
    while ( (luai_ctype_[v15 + 1] & 2) != 0 );
LABEL_22:
    v14 = 1;
    goto LABEL_23;
  }
  v10 = 0;
  v14 = 0;
LABEL_23:
  v16 = v4 - 1;
  do
  {
    v18 = (unsigned __int8)*++v16;
    v17 = v18;
  }
  while ( (luai_ctype_[v18 + 1] & 8) != 0 );
  v19 = v14 ^ 1;
  if ( v17 )
    v19 = 1;
  if ( (v19 & 1) == 0 )
  {
    if ( v7 )
      v20 = v10;
    else
      v20 = -v10;
    v21 = *(double *)&v20;
    v22 = 19;
    goto LABEL_32;
  }
  if ( !strpbrk(__s1, "nN") )
  {
    v21 = strtod(__s1, &v27);
    v16 = v27;
    if ( v27 != __s1 )
    {
      v24 = (unsigned __int8)*v27;
      if ( (luai_ctype_[v24 + 1] & 8) != 0 )
      {
        v25 = v27 + 1;
        do
        {
          v27 = v25;
          v26 = (unsigned __int8)*v25++;
          LODWORD(v24) = v26;
        }
        while ( (luai_ctype_[v26 + 1] & 8) != 0 );
        v16 = v25 - 1;
      }
      if ( !(_DWORD)v24 )
      {
        v22 = 3;
LABEL_32:
        *(double *)a2 = v21;
        *(_DWORD *)(a2 + 8) = v22;
        return v16 - __s1 + 1;
      }
    }
  }
  return 0;
}
