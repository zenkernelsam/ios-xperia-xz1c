// __pcre_is_newline @ 0x1004b3474
__int64 __fastcall _pcre_is_newline(unsigned __int8 *a1, int a2, __int64 a3, int *a4, int a5)
{
  int v5; // w9
  int v6; // w8
  int v7; // w9
  unsigned __int8 v8; // w8
  int v9; // w10
  int v10; // w11
  int v11; // w12
  __int64 v12; // x8
  int v13; // w8

  v5 = *a1;
  if ( a5 && (unsigned int)v5 >= 0xC0 )
  {
    v6 = a1[1] & 0x3F;
    if ( (v5 & 0x20) == 0 )
    {
      v5 = a1[1] & 0x3F | ((v5 & 0x1F) << 6);
      goto LABEL_13;
    }
    if ( (v5 & 0x10) != 0 )
    {
      if ( (v5 & 8) != 0 )
      {
        v9 = a1[2] & 0x3F;
        v10 = a1[3] & 0x3F;
        v11 = a1[4] & 0x3F;
        if ( (v5 & 4) == 0 )
        {
          v5 = ((v5 & 3) << 24) | (v6 << 18) | (v9 << 12) | (v10 << 6) | v11;
          goto LABEL_13;
        }
        v7 = ((v5 & 1) << 30) | (v6 << 24) | (v9 << 18) | (v10 << 12) | (v11 << 6);
        v8 = a1[5];
      }
      else
      {
        v7 = ((v5 & 7) << 18) | (v6 << 12) | ((a1[2] & 0x3F) << 6);
        v8 = a1[3];
      }
    }
    else
    {
      v7 = ((v5 & 0xF) << 12) | (v6 << 6);
      v8 = a1[2];
    }
    v5 = v7 & 0xFFFFFFC0 | v8 & 0x3F;
  }
LABEL_13:
  if ( a2 != 2 )
  {
    v12 = 0;
    if ( v5 > 132 )
    {
      if ( (unsigned int)(v5 - 8232) >= 2 )
      {
        if ( v5 != 133 )
          return v12;
        if ( a5 )
          v13 = 2;
        else
          v13 = 1;
      }
      else
      {
        v13 = 3;
      }
LABEL_31:
      *a4 = v13;
      return 1;
    }
    if ( (unsigned int)(v5 - 10) >= 3 )
    {
      if ( v5 != 13 )
        return v12;
      goto LABEL_23;
    }
LABEL_19:
    v13 = 1;
    goto LABEL_31;
  }
  if ( v5 == 10 )
    goto LABEL_19;
  if ( v5 == 13 )
  {
LABEL_23:
    v13 = 1;
    if ( a3 - 1 > (unsigned __int64)a1 )
    {
      if ( a1[1] == 10 )
        v13 = 2;
      else
        v13 = 1;
    }
    goto LABEL_31;
  }
  return 0;
}
