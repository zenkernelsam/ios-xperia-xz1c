// _VLESS_VISION_unpadding @ 0x1004cf2c8
size_t __fastcall VLESS_VISION_unpadding(__int64 a1, char *__dst, int *a3, char *__src, int a5)
{
  size_t v8; // x20
  int v9; // w26
  int v13; // w8
  int v14; // w9
  int v15; // w10
  int v16; // w25
  int v17; // w8
  bool v18; // vf
  int v19; // w9
  int v20; // w10
  int v21; // w9
  __int64 v22; // x11
  bool v23; // cc
  int v24; // w8
  unsigned __int8 *v25; // x9
  __int64 v26; // x10
  __int64 v27; // x12
  int v28; // t1
  int v29; // w8
  size_t v30; // x25
  unsigned int v31; // w10
  unsigned int v32; // w9
  int v33; // w9
  __int64 v34; // x8
  size_t v35; // x23
  __int64 v36; // [xsp+8h] [xbp-58h]

  if ( !a1 || !__dst || !a3 )
  {
    if ( a3 )
      *a3 = 0;
    return 4294967288LL;
  }
  v8 = 0;
  v9 = *a3;
  *a3 = 0;
  if ( !__src || a5 < 1 )
    return v8;
  if ( *(_DWORD *)(a1 + 40) || !*(_DWORD *)(a1 + 24) )
  {
    if ( v9 >= a5 )
      v8 = (unsigned int)a5;
    else
      v8 = (unsigned int)v9;
    if ( (int)v8 >= 1 )
    {
      memcpy(__dst, __src, v8);
      *a3 += v8;
    }
    return v8;
  }
  v8 = 0;
  v36 = a1 + 44;
  v13 = *(_DWORD *)(a1 + 28);
  while ( 1 )
  {
    if ( v13 > 0 )
    {
      v14 = *a3;
      v15 = v9 - *a3;
      if ( v15 < 1 )
        return v8;
      if ( v13 >= a5 - (int)v8 )
        v13 = a5 - v8;
      if ( v13 >= v15 )
        v16 = v9 - *a3;
      else
        v16 = v13;
      if ( a5 - (int)v8 >= 1 )
      {
        sub_1004CF0E4(a1);
        v14 = *a3;
      }
      memcpy(&__dst[v14], &__src[(int)v8], v16);
      *a3 += v16;
      v8 = (unsigned int)(v16 + v8);
      v17 = *(_DWORD *)(a1 + 28);
      v18 = __OFSUB__(v17, v16);
      v13 = v17 - v16;
      *(_DWORD *)(a1 + 28) = v13;
      if ( !((v13 < 0) ^ v18 | (v13 == 0)) )
        goto LABEL_62;
      v19 = *(_DWORD *)(a1 + 32);
      if ( v19 >= 1 )
      {
LABEL_33:
        v20 = a5 - v8;
        if ( v19 < a5 - (int)v8 )
          v20 = v19;
        v8 = (unsigned int)(v20 + v8);
        v18 = __OFSUB__(v19, v20);
        v21 = v19 - v20;
        *(_DWORD *)(a1 + 32) = v21;
        if ( !((v21 < 0) ^ v18 | (v21 == 0)) )
          goto LABEL_62;
      }
LABEL_60:
      v33 = *(unsigned __int8 *)(a1 + 36);
      if ( v33 == 1 )
      {
        *(_DWORD *)(a1 + 24) = 0;
      }
      else
      {
        if ( v33 != 2 )
          goto LABEL_62;
        *(_DWORD *)(a1 + 40) = 1;
      }
      v34 = *a3;
      if ( a5 - (int)v8 >= v9 - (int)v34 )
        v35 = (unsigned int)(v9 - v34);
      else
        v35 = (unsigned int)(a5 - v8);
      if ( (int)v35 >= 1 )
      {
        memcpy(&__dst[v34], &__src[(int)v8], v35);
        *a3 += v35;
        return (unsigned int)(v35 + v8);
      }
      return v8;
    }
    v19 = *(_DWORD *)(a1 + 32);
    if ( v19 > 0 )
      goto LABEL_33;
    if ( *(_DWORD *)(a1 + 20) )
    {
      v22 = *(int *)(a1 + 16);
      v23 = (int)v22 > 15 || a5 <= (int)v8;
      if ( v23 )
      {
        if ( (int)v22 < 16 )
          return v8;
      }
      else
      {
        v24 = v22 + 1;
        v25 = (unsigned __int8 *)&__src[(int)v8];
        v26 = (int)v8 + 1LL;
        do
        {
          v27 = v22;
          v28 = *v25++;
          if ( v28 != *(unsigned __int8 *)(a1 + v22) )
          {
            v8 = 4294967291LL;
            goto LABEL_65;
          }
          *(_DWORD *)(a1 + 16) = v24;
          v8 = (unsigned int)(v8 + 1);
          if ( v22 > 14 )
            break;
          ++v22;
          ++v24;
          v23 = v26++ < (unsigned int)a5;
        }
        while ( v23 );
        if ( v27 < 15 )
          return v8;
      }
      *(_DWORD *)(a1 + 20) = 0;
    }
    v29 = *(_DWORD *)(a1 + 52);
    if ( a5 - (int)v8 >= 5 - v29 )
      v30 = (unsigned int)(5 - v29);
    else
      v30 = (unsigned int)(a5 - v8);
    if ( (int)v30 >= 1 )
    {
      memcpy((void *)(v36 + v29), &__src[(int)v8], v30);
      v29 = *(_DWORD *)(a1 + 52) + v30;
      *(_DWORD *)(a1 + 52) = v29;
      v8 = (unsigned int)(v30 + v8);
    }
    if ( v29 < 5 )
      return v8;
    v31 = *(unsigned __int8 *)(a1 + 44);
    v13 = __rev16(*(unsigned __int16 *)(a1 + 45));
    v32 = __rev16(*(unsigned __int16 *)(a1 + 47));
    *(_DWORD *)(a1 + 28) = v13;
    *(_DWORD *)(a1 + 32) = v32;
    *(_DWORD *)(a1 + 52) = 0;
    *(_BYTE *)(a1 + 36) = v31;
    if ( v31 >= 3 )
      break;
    if ( !(v13 | v32) )
    {
      v13 = 0;
      goto LABEL_60;
    }
LABEL_62:
    if ( (int)v8 >= a5 )
      return v8;
  }
  v8 = 4294967290LL;
LABEL_65:
  *(_DWORD *)(a1 + 376) = v8;
  return v8;
}
