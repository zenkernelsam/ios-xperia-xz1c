// __pcre_valid_utf @ 0x1004b48e8
__int64 __fastcall _pcre_valid_utf(unsigned __int8 *a1, int a2, int *a3)
{
  unsigned __int8 *v3; // x8
  int v4; // t1
  unsigned __int8 *i; // x8
  int v6; // w10
  unsigned int v7; // w11
  unsigned int v8; // w13
  unsigned int v9; // w12
  int v10; // w14
  char v11; // t1
  char v12; // t1
  int v14; // w9
  int v15; // w9
  int v16; // w8
  int v17; // w8
  int v18; // w8
  __int64 v19; // x8
  int v20; // w8

  if ( a2 < 0 )
  {
    a2 = -1;
    v3 = a1;
    do
    {
      v4 = *v3++;
      ++a2;
    }
    while ( v4 );
  }
  if ( a2 < 1 )
    return 0;
  for ( i = a1; ; ++i )
  {
    v6 = a2 - 1;
    if ( ((char)*i & 0x80000000) == 0 )
      goto LABEL_35;
    v7 = *i;
    if ( v7 <= 0xBF )
    {
      *a3 = (_DWORD)i - (_DWORD)a1;
      return 20;
    }
    if ( v7 >= 0xFE )
    {
      *a3 = (_DWORD)i - (_DWORD)a1;
      return 21;
    }
    v8 = _pcre_utf8_table4[*i & 0x3F];
    if ( a2 <= v8 )
    {
      *a3 = (_DWORD)i - (_DWORD)a1;
      return v8 - v6;
    }
    v10 = (_DWORD)i + 1;
    v9 = i[1];
    if ( (v9 & 0xC0) != 0x80 )
    {
      *a3 = ~(_DWORD)a1 + v10;
      return 6;
    }
    v6 -= v8;
    if ( _pcre_utf8_table4[*i & 0x3F] > 2u )
      break;
    if ( v8 == 1 )
    {
      if ( (v7 & 0x3E) == 0 )
      {
        *a3 = ~(_DWORD)a1 + v10;
        return 15;
      }
LABEL_34:
      ++i;
      goto LABEL_35;
    }
    if ( v8 != 2 )
      goto LABEL_33;
    v11 = i[2];
    i += 2;
    if ( (v11 & 0xC0) != 0x80 )
    {
      v16 = (_DWORD)i - (_DWORD)a1;
      goto LABEL_61;
    }
    if ( v7 == 224 && (v9 & 0x20) == 0 )
    {
      *a3 = (_DWORD)i - (_DWORD)a1 - 2;
      return 16;
    }
    if ( v7 == 237 && v9 >= 0xA0 )
    {
      *a3 = (_DWORD)i - (_DWORD)a1 - 2;
      return 14;
    }
LABEL_35:
    a2 = v6;
    if ( v6 <= 0 )
      return 0;
  }
  if ( v8 == 3 )
  {
    if ( (i[2] & 0xC0) != 0x80 )
    {
      v17 = (_DWORD)i - (_DWORD)a1;
      goto LABEL_62;
    }
    v12 = i[3];
    i += 3;
    if ( (v12 & 0xC0) != 0x80 )
    {
      v18 = (_DWORD)i - (_DWORD)a1;
      goto LABEL_67;
    }
    if ( v7 == 240 && (v9 & 0x30) == 0 )
    {
      *a3 = (_DWORD)i - (_DWORD)a1 - 3;
      return 17;
    }
    if ( v7 > 0xF4 || v7 == 244 && v9 >= 0x90 )
    {
      *a3 = (_DWORD)i - (_DWORD)a1 - 3;
      return 13;
    }
    goto LABEL_35;
  }
  if ( v8 == 4 )
  {
    v14 = (_DWORD)i + 2;
    if ( (i[2] & 0xC0) != 0x80 )
      goto LABEL_56;
    v15 = (_DWORD)i + 3;
    if ( (i[3] & 0xC0) == 0x80 )
    {
      v10 = (_DWORD)i + 4;
      if ( (i[4] & 0xC0) == 0x80 )
      {
        v19 = 11;
        if ( v7 == 248 && (v9 & 0x38) == 0 )
        {
          *a3 = v10 - (_DWORD)a1 - 4;
          return 18;
        }
        goto LABEL_59;
      }
      v20 = v10 - (_DWORD)a1;
      goto LABEL_70;
    }
LABEL_66:
    v18 = v15 - (_DWORD)a1;
LABEL_67:
    *a3 = v18 - 3;
    return 8;
  }
  if ( v8 != 5 )
  {
LABEL_33:
    if ( v8 >= 4 )
    {
      v19 = 12;
      goto LABEL_59;
    }
    goto LABEL_34;
  }
  v14 = (_DWORD)i + 2;
  if ( (i[2] & 0xC0) == 0x80 )
  {
    v15 = (_DWORD)i + 3;
    if ( (i[3] & 0xC0) == 0x80 )
    {
      if ( (i[4] & 0xC0) == 0x80 )
      {
        v10 = (_DWORD)i + 5;
        if ( (i[5] & 0xC0) != 0x80 )
        {
          *a3 = (_DWORD)i - (_DWORD)a1;
          return 10;
        }
        v19 = 12;
        if ( v7 == 252 && (v9 & 0x3C) == 0 )
        {
          *a3 = v10 - (_DWORD)a1 - 5;
          return 19;
        }
LABEL_59:
        *a3 = v10 - (_DWORD)a1 - v8;
        return v19;
      }
      v20 = (_DWORD)i + 4 - (_DWORD)a1;
LABEL_70:
      *a3 = v20 - 4;
      return 9;
    }
    goto LABEL_66;
  }
LABEL_56:
  v16 = v14 - (_DWORD)a1;
LABEL_61:
  v17 = v16 - 2;
LABEL_62:
  *a3 = v17;
  return 7;
}
