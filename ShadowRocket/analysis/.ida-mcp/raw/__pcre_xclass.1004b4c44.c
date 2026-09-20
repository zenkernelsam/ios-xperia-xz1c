// __pcre_xclass @ 0x1004b4c44
bool __fastcall _pcre_xclass(unsigned int a1, _BYTE *a2)
{
  _BOOL8 result; // x0
  unsigned __int8 *v4; // x10
  int v5; // w11
  unsigned __int8 *v6; // x12
  unsigned int v7; // w11
  unsigned __int8 *v8; // x12
  unsigned int v9; // w11
  int v10; // w12
  int v11; // w12
  int v12; // w13
  int v13; // w14
  int v14; // w15
  int v15; // w13
  int v16; // w14
  int v17; // w15
  unsigned int v18; // w13
  int v19; // w10
  int v20; // w14
  int v21; // w15
  int v22; // w16

  result = *a2 & 1;
  if ( a1 <= 0xFF )
  {
    if ( (*a2 & 4) == 0 )
    {
      if ( (*a2 & 2) != 0 )
        return ((unsigned __int8)a2[((unsigned __int64)a1 >> 3) + 1] >> (a1 & 7)) & 1;
      return result;
    }
    if ( (*a2 & 2) != 0 && (((unsigned __int8)a2[((unsigned __int64)a1 >> 3) + 1] >> (a1 & 7)) & 1) != 0 )
      return !(*a2 & 1);
  }
  if ( (*a2 & 2) != 0 )
    v4 = a2 + 33;
  else
    v4 = a2 + 1;
  do
  {
    while ( 1 )
    {
      v5 = *v4;
      if ( v5 == 1 )
        break;
      if ( v5 == 2 )
      {
        v6 = v4 + 2;
        v7 = v4[1];
        if ( v7 >= 0xC0 )
        {
          if ( (v7 & 0x20) != 0 )
          {
            v10 = *v6 & 0x3F;
            if ( (v7 & 0x10) != 0 )
            {
              if ( (v7 & 8) != 0 )
              {
                v12 = v4[3] & 0x3F;
                v13 = v4[4] & 0x3F;
                v14 = v4[5] & 0x3F;
                if ( (v7 & 4) != 0 )
                {
                  v7 = ((v7 & 1) << 30) | (v10 << 24) | (v12 << 18) | (v13 << 12) | (v14 << 6) | v4[6] & 0x3F;
                  v6 = v4 + 7;
                }
                else
                {
                  v7 = ((v7 & 3) << 24) | (v10 << 18) | (v12 << 12) | (v13 << 6) | v14;
                  v6 = v4 + 6;
                }
              }
              else
              {
                v7 = ((v7 & 7) << 18) | (v10 << 12) | ((v4[3] & 0x3F) << 6) | v4[4] & 0x3F;
                v6 = v4 + 5;
              }
            }
            else
            {
              v7 = ((v7 & 0xF) << 12) | (v10 << 6) | v4[3] & 0x3F;
              v6 = v4 + 4;
            }
          }
          else
          {
            v6 = v4 + 3;
            v7 = v4[2] & 0x3F | ((v7 & 0x1F) << 6);
          }
        }
        v4 = v6 + 1;
        v18 = *v6;
        if ( v18 >= 0xC0 )
        {
          if ( (v18 & 0x20) != 0 )
          {
            v19 = *v4 & 0x3F;
            if ( (v18 & 0x10) != 0 )
            {
              if ( (v18 & 8) != 0 )
              {
                v20 = v6[2] & 0x3F;
                v21 = v6[3] & 0x3F;
                v22 = v6[4] & 0x3F;
                if ( (v18 & 4) != 0 )
                {
                  v18 = ((v18 & 1) << 30) | (v19 << 24) | (v20 << 18) | (v21 << 12) | (v22 << 6) | v6[5] & 0x3F;
                  v4 = v6 + 6;
                }
                else
                {
                  v18 = ((v18 & 3) << 24) | (v19 << 18) | (v20 << 12) | (v21 << 6) | v22;
                  v4 = v6 + 5;
                }
              }
              else
              {
                v18 = ((v18 & 7) << 18) | (v19 << 12) | ((v6[2] & 0x3F) << 6) | v6[3] & 0x3F;
                v4 = v6 + 4;
              }
            }
            else
            {
              v18 = ((v18 & 0xF) << 12) | (v19 << 6) | v6[2] & 0x3F;
              v4 = v6 + 3;
            }
          }
          else
          {
            v4 = v6 + 2;
            v18 = v6[1] & 0x3F | ((v18 & 0x1F) << 6);
          }
        }
        if ( v7 <= a1 && v18 >= a1 )
          return !(*a2 & 1);
      }
      else
      {
        ++v4;
        if ( !v5 )
          return result;
      }
    }
    v8 = v4 + 2;
    v9 = v4[1];
    if ( v9 >= 0xC0 )
    {
      if ( (v9 & 0x20) != 0 )
      {
        v11 = *v8 & 0x3F;
        if ( (v9 & 0x10) != 0 )
        {
          if ( (v9 & 8) != 0 )
          {
            v15 = v4[3] & 0x3F;
            v16 = v4[4] & 0x3F;
            v17 = v4[5] & 0x3F;
            if ( (v9 & 4) != 0 )
            {
              v9 = ((v9 & 1) << 30) | (v11 << 24) | (v15 << 18) | (v16 << 12) | (v17 << 6) | v4[6] & 0x3F;
              v8 = v4 + 7;
            }
            else
            {
              v9 = ((v9 & 3) << 24) | (v11 << 18) | (v15 << 12) | (v16 << 6) | v17;
              v8 = v4 + 6;
            }
          }
          else
          {
            v9 = ((v9 & 7) << 18) | (v11 << 12) | ((v4[3] & 0x3F) << 6) | v4[4] & 0x3F;
            v8 = v4 + 5;
          }
        }
        else
        {
          v9 = ((v9 & 0xF) << 12) | (v11 << 6) | v4[3] & 0x3F;
          v8 = v4 + 4;
        }
      }
      else
      {
        v8 = v4 + 3;
        v9 = v4[2] & 0x3F | ((v9 & 0x1F) << 6);
      }
    }
    v4 = v8;
  }
  while ( v9 != a1 );
  return !(*a2 & 1);
}
