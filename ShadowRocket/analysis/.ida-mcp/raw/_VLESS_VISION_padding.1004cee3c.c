// _VLESS_VISION_padding @ 0x1004cee3c
__int64 __fastcall VLESS_VISION_padding(__int64 a1, char *__dst, int *a3, void *__src, size_t __n)
{
  char *v7; // x22
  size_t v8; // x19
  int v10; // w24
  __int64 result; // x0
  int v12; // w8
  int v13; // w0
  char v14; // w26
  int v15; // w25
  unsigned int v16; // w27
  int v17; // w28
  int v18; // w8
  int v19; // w9
  int v20; // w28
  char *v21; // x23
  __int16 v22; // [xsp+Ah] [xbp-56h] BYREF
  char v23; // [xsp+Dh] [xbp-53h] BYREF
  unsigned __int16 __buf; // [xsp+Eh] [xbp-52h] BYREF

  if ( a3 )
  {
    if ( a1 )
    {
      v7 = __dst;
      if ( __dst )
      {
        v8 = __n;
        if ( (__n & 0x80000000) == 0 )
        {
          v10 = *a3;
          *a3 = 0;
          if ( *(_DWORD *)(a1 + 60) )
            goto LABEL_6;
          if ( *(_DWORD *)(a1 + 64) )
          {
            result = 0;
            *(_QWORD *)(a1 + 60) = 1;
            if ( !__src )
              return result;
LABEL_13:
            if ( !(_DWORD)__n )
              return result;
            if ( v10 < (int)__n )
              return 4294967289LL;
            memcpy(__dst, __src, (unsigned int)__n);
            *a3 = v8;
            return v8;
          }
          if ( !*(_DWORD *)(a1 + 56) )
          {
LABEL_6:
            result = 0;
            if ( !__src )
              return result;
            goto LABEL_13;
          }
          if ( __src && (_DWORD)__n )
          {
            sub_1004CF0E4(a1);
          }
          else if ( !__src )
          {
            v15 = 0;
            v23 = 0;
            v22 = 0;
            goto LABEL_36;
          }
          v12 = *(_DWORD *)(a1 + 76);
          if ( (unsigned int)v8 >= 6 && v12 )
          {
            v13 = sub_1004CF1AC(__src, v8);
            if ( v13 <= 0 )
              v8 = (unsigned int)v8;
            else
              v8 = (unsigned int)v13;
            v12 = *(_DWORD *)(a1 + 76);
          }
          v23 = 0;
          v22 = 0;
          if ( v12 && (unsigned int)sub_1004CF248(__src, (unsigned int)v8, &v23, &v22) && v23 == 23 )
          {
            if ( *(_DWORD *)(a1 + 84) )
            {
              v14 = 1;
              if ( *(_DWORD *)(a1 + 92) )
              {
                *(_DWORD *)(a1 + 64) = 1;
                v14 = 2;
              }
            }
            else
            {
              v14 = 1;
            }
            v15 = v8;
            goto LABEL_42;
          }
          v15 = v8;
LABEL_36:
          if ( *(_DWORD *)(a1 + 80) || *(int *)(a1 + 72) > 1 )
          {
            v14 = 0;
LABEL_43:
            if ( v15 >= 0x10000 )
              return 4294967289LL;
            if ( v15 <= 899 )
            {
              v17 = *(_DWORD *)(a1 + 76);
              arc4random_buf(&__buf, 2u);
              v16 = HIBYTE(__buf);
              if ( v17 )
                v16 = (unsigned __int16)(_byteswap_ushort(__buf) % 0x1F4u + 900) - v15;
            }
            else
            {
              v16 = 0;
            }
            v18 = *(_DWORD *)(a1 + 68);
            v19 = v18 ? 21 : 5;
            v20 = v16 + v15 + v19;
            if ( v10 < v20 )
              return 4294967289LL;
            if ( v18 )
            {
              *(_OWORD *)v7 = *(_OWORD *)a1;
              v7 += 16;
              *(_DWORD *)(a1 + 68) = 0;
            }
            *v7 = v14;
            v7[1] = BYTE1(v15);
            v7[2] = v15;
            v7[3] = BYTE1(v16);
            v21 = v7 + 5;
            v7[4] = v16;
            if ( v15 >= 1 )
            {
              memcpy(v7 + 5, __src, (unsigned int)v15);
              v21 += (unsigned int)v15;
            }
            if ( v16 )
              arc4random_buf(v21, v16);
            *a3 = v20;
            return v8;
          }
          v14 = 1;
LABEL_42:
          *(_DWORD *)(a1 + 56) = 0;
          goto LABEL_43;
        }
      }
    }
  }
  if ( a3 )
    *a3 = 0;
  return 4294967288LL;
}
