// __pcre_was_newline @ 0x1004b35c0
__int64 __fastcall _pcre_was_newline(_BYTE *a1, int a2, unsigned __int64 a3, int *a4, int a5)
{
  int v5; // w9
  int v6; // t1
  int v7; // w8
  int v8; // t1
  int v9; // w9
  char v10; // w8
  int v11; // w10
  int v12; // w11
  int v13; // w12
  __int64 v14; // x8
  int v15; // w8

  if ( !a5 )
  {
    v8 = (unsigned __int8)*--a1;
    v5 = v8;
    goto LABEL_15;
  }
  do
  {
    v6 = (unsigned __int8)*--a1;
    v5 = v6;
  }
  while ( (v6 & 0xC0) == 0x80 );
  if ( (unsigned int)v5 >= 0xC0 )
  {
    v7 = a1[1] & 0x3F;
    if ( (v5 & 0x20) == 0 )
    {
      v5 = a1[1] & 0x3F | ((v5 & 0x1F) << 6);
      goto LABEL_15;
    }
    if ( (v5 & 0x10) != 0 )
    {
      if ( (v5 & 8) != 0 )
      {
        v11 = a1[2] & 0x3F;
        v12 = a1[3] & 0x3F;
        v13 = a1[4] & 0x3F;
        if ( (v5 & 4) == 0 )
        {
          v5 = ((v5 & 3) << 24) | (v7 << 18) | (v11 << 12) | (v12 << 6) | v13;
          goto LABEL_15;
        }
        v9 = ((v5 & 1) << 30) | (v7 << 24) | (v11 << 18) | (v12 << 12) | (v13 << 6);
        v10 = a1[5];
      }
      else
      {
        v9 = ((v5 & 7) << 18) | (v7 << 12) | ((a1[2] & 0x3F) << 6);
        v10 = a1[3];
      }
    }
    else
    {
      v9 = ((v5 & 0xF) << 12) | (v7 << 6);
      v10 = a1[2];
    }
    v5 = v9 & 0xFFFFFFC0 | v10 & 0x3F;
  }
LABEL_15:
  if ( a2 != 2 )
  {
    v14 = 0;
    if ( v5 > 132 )
    {
      if ( (unsigned int)(v5 - 8232) >= 2 )
      {
        if ( v5 != 133 )
          return v14;
        if ( a5 )
          v15 = 2;
        else
          v15 = 1;
      }
      else
      {
        v15 = 3;
      }
LABEL_33:
      *a4 = v15;
      return 1;
    }
    if ( (unsigned int)(v5 - 11) >= 3 )
    {
      if ( v5 != 10 )
        return v14;
      goto LABEL_25;
    }
LABEL_21:
    v15 = 1;
    goto LABEL_33;
  }
  if ( v5 == 13 )
    goto LABEL_21;
  if ( v5 == 10 )
  {
LABEL_25:
    v15 = 1;
    if ( (unsigned __int64)a1 > a3 )
    {
      if ( *(a1 - 1) == 13 )
        v15 = 2;
      else
        v15 = 1;
    }
    goto LABEL_33;
  }
  return 0;
}
