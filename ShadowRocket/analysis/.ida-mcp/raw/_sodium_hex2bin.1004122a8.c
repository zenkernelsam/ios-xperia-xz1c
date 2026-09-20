// _sodium_hex2bin @ 0x1004122a8
__int64 __fastcall sodium_hex2bin(
        __int64 a1,
        unsigned __int64 a2,
        __int64 a3,
        unsigned __int64 a4,
        char *a5,
        unsigned __int64 *a6,
        _QWORD *a7)
{
  unsigned __int64 *v8; // x19
  int v12; // w28
  unsigned __int64 v13; // x26
  unsigned __int64 v14; // x19
  unsigned __int64 v15; // x27
  int v16; // w1
  unsigned int v17; // w9
  char v18; // w8
  int v19; // w8
  __int64 result; // x0
  int *v21; // x0
  char v23; // [xsp+Ch] [xbp-64h]

  v8 = a6;
  if ( a4 )
  {
    v12 = 0;
    v13 = 0;
    v14 = 0;
    v23 = 0;
    while ( 1 )
    {
      v15 = v14;
      while ( 1 )
      {
        v16 = *(unsigned __int8 *)(a3 + v15);
        v17 = (v16 ^ 0x30) + 65526;
        if ( (unsigned __int8)((unsigned __int16)(((unsigned __int8)((v16 & 0xDF) - 55) - 10)
                                                ^ ((unsigned __int8)((v16 & 0xDF) - 55) - 16)) >> 8)
           | BYTE1(v17) )
        {
          break;
        }
        v18 = 1;
        if ( !a5 || v12 )
          goto LABEL_24;
        if ( !strchr(a5, v16) )
          goto LABEL_20;
        v12 = 0;
        if ( ++v15 >= a4 )
        {
          if ( a4 <= v14 + 1 )
            v15 = v14 + 1;
          else
            v15 = a4;
          goto LABEL_20;
        }
      }
      if ( v13 >= a2 )
        break;
      v19 = ((unsigned __int16)(((unsigned __int8)((v16 & 0xDF) - 55) - 10) ^ ((unsigned __int8)((v16 & 0xDF) - 55) - 16)) >> 8)
          & ((v16 & 0xDF) - 55)
          | (v17 >> 8) & (v16 ^ 0x30);
      if ( v12 )
        *(_BYTE *)(a1 + v13++) = v23 | v19;
      else
        v23 = 16 * v19;
      v12 ^= 0xFFu;
      v14 = v15 + 1;
      if ( v15 + 1 >= a4 )
      {
        v18 = 1;
        ++v15;
        goto LABEL_24;
      }
    }
    v21 = __error();
    v18 = 0;
    *v21 = 34;
LABEL_24:
    if ( v12 )
    {
      --v15;
      v13 = 0;
      *__error() = 22;
    }
    else
    {
      if ( (v18 & 1) != 0 )
      {
LABEL_20:
        v8 = a6;
        goto LABEL_21;
      }
      v13 = 0;
    }
    result = 0xFFFFFFFFLL;
    v8 = a6;
    if ( !a7 )
      goto LABEL_29;
LABEL_22:
    *a7 = a3 + v15;
    goto LABEL_31;
  }
  v13 = 0;
  v15 = 0;
LABEL_21:
  result = 0;
  if ( a7 )
    goto LABEL_22;
LABEL_29:
  if ( v15 != a4 )
  {
    *__error() = 22;
    result = 0xFFFFFFFFLL;
  }
LABEL_31:
  if ( v8 )
    *v8 = v13;
  return result;
}
