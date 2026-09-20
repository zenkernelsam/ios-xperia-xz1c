// _ZSTD_getFrameHeader_advanced @ 0x1004e0b6c
size_t __fastcall ZSTD_getFrameHeader_advanced(__int64 a1, char *__src, size_t __n, __int64 a4)
{
  size_t v7; // x19
  unsigned __int64 v9; // x0
  unsigned int v10; // w8
  unsigned __int64 v11; // x9
  unsigned __int64 v12; // x9
  int v13; // w8
  unsigned int v14; // w10
  unsigned int v15; // w12
  int v16; // w11
  __int64 v17; // x12
  unsigned __int64 v18; // x8
  unsigned int __dst; // [xsp+Ch] [xbp-24h] BYREF

  if ( (_DWORD)a4 )
    v7 = 1;
  else
    v7 = 5;
  if ( !__src && __n )
    return -1;
  if ( v7 <= __n )
  {
    *(_OWORD *)(a1 + 16) = 0u;
    *(_OWORD *)(a1 + 32) = 0u;
    *(_OWORD *)a1 = 0u;
    if ( (_DWORD)a4 == 1 || *(_DWORD *)__src == -47205080 )
    {
      v9 = sub_1004E0B00(__src, __n, a4);
      if ( v9 <= __n )
      {
        *(_DWORD *)(a1 + 24) = v9;
        v10 = (unsigned __int8)__src[v7 - 1];
        if ( (v10 & 8) != 0 )
        {
          return -14;
        }
        else
        {
          if ( (v10 & 0x20) != 0 )
          {
            v12 = 0;
          }
          else
          {
            v11 = (unsigned __int8)__src[v7];
            if ( v11 > 0xAF )
              return -16;
            ++v7;
            v12 = (1LL << ((unsigned __int8)(v11 >> 3) + 10))
                + ((unsigned __int64)(1LL << ((unsigned __int8)(v11 >> 3) + 10)) >> 3) * (v11 & 7);
          }
          v14 = v10 & 3;
          v15 = v10 >> 6;
          if ( v14 > 1 )
          {
            if ( v14 == 2 )
            {
              v14 = *(unsigned __int16 *)&__src[v7];
              v7 += 2LL;
            }
            else
            {
              v14 = *(_DWORD *)&__src[v7];
              v7 += 4LL;
            }
          }
          else if ( (v10 & 3) != 0 )
          {
            v14 = (unsigned __int8)__src[v7++];
          }
          v16 = (v10 >> 2) & 1;
          if ( v10 >> 6 > 1 )
          {
            if ( v15 == 2 )
              v17 = *(unsigned int *)&__src[v7];
            else
              v17 = *(_QWORD *)&__src[v7];
          }
          else if ( v15 )
          {
            v17 = *(unsigned __int16 *)&__src[v7] + 256LL;
          }
          else if ( (v10 & 0x20) != 0 )
          {
            v17 = (unsigned __int8)__src[v7];
          }
          else
          {
            v17 = -1;
          }
          v7 = 0;
          if ( (v10 & 0x20) != 0 )
            v18 = v17;
          else
            v18 = v12;
          *(_QWORD *)a1 = v17;
          *(_QWORD *)(a1 + 8) = v18;
          if ( v18 >= 0x20000 )
            LODWORD(v18) = 0x20000;
          *(_DWORD *)(a1 + 16) = v18;
          *(_DWORD *)(a1 + 20) = 0;
          *(_DWORD *)(a1 + 28) = v14;
          *(_DWORD *)(a1 + 32) = v16;
        }
      }
      else
      {
        return v9;
      }
    }
    else
    {
      if ( *(_DWORD *)__src >> 4 != 25481893 )
        return -10;
      v7 = 8;
      if ( __n >= 8 )
      {
        *(_DWORD *)(a1 + 20) = 1;
        v13 = *(_DWORD *)__src - 407710288;
        *(_DWORD *)(a1 + 24) = 8;
        *(_DWORD *)(a1 + 28) = v13;
        *(_QWORD *)a1 = *((unsigned int *)__src + 1);
        return 0;
      }
    }
  }
  else if ( __n )
  {
    if ( (_DWORD)a4 != 1 )
    {
      __dst = -47205080;
      memcpy(&__dst, __src, __n);
      if ( __dst != -47205080 )
      {
        __dst = 407710288;
        memcpy(&__dst, __src, __n);
        if ( __dst >> 4 != 25481893 )
          return -10;
      }
    }
  }
  return v7;
}
