// _verify_simple_client_post_decrypt @ 0x1004a2408
__int64 __fastcall verify_simple_client_post_decrypt(__int64 a1, void **a2, int a3, size_t *a4)
{
  void *v7; // x21
  char **v8; // x27
  int v9; // w8
  int v10; // w24
  char *v11; // x22
  char *v12; // x0
  size_t v13; // x25
  _BYTE *v14; // x0
  _BYTE *v15; // x23
  _BYTE *v16; // x24
  unsigned __int64 v17; // x8
  __int64 v18; // x9
  unsigned __int64 v19; // x26
  __int64 v21; // x8
  size_t v22; // x2
  void *v23; // x0
  size_t v24; // x1
  signed __int64 v25; // x22

  v7 = *a2;
  v8 = *(char ***)(a1 + 72);
  v9 = *((_DWORD *)v8 + 2);
  v10 = v9 + a3;
  v11 = *v8;
  if ( v9 + a3 > *((_DWORD *)v8 + 3) )
  {
    v12 = (char *)realloc(*v8, v10);
    if ( !v12 )
      return 0xFFFFFFFFLL;
    v11 = v12;
    *v8 = v12;
    *((_DWORD *)v8 + 3) = v10;
    v9 = *((_DWORD *)v8 + 2);
  }
  memmove(&v11[v9], v7, a3);
  v13 = *((int *)v8 + 2) + (__int64)a3;
  *((_DWORD *)v8 + 2) = v13;
  v14 = malloc(v13);
  v15 = v14;
  v16 = v14;
  if ( (int)v13 < 3 )
  {
LABEL_14:
    v25 = v16 - v15;
    if ( *(_DWORD *)a4 < (int)v16 - (int)v15 )
    {
      v23 = *a2;
      v24 = 2 * (int)v25;
      *a4 = v24;
      v7 = realloc(v23, v24);
      *a2 = v7;
    }
    memmove(v7, v15, (int)v25);
    free(v15);
  }
  else
  {
    v16 = v14;
    while ( 1 )
    {
      v17 = (unsigned __int8)*v11;
      v18 = (unsigned __int8)v11[1];
      v19 = v18 | (v17 << 8);
      if ( v17 > 0x1F || (unsigned int)v19 <= 6 )
      {
        free(v15);
        *((_DWORD *)v8 + 2) = 0;
        return 4294967294LL;
      }
      if ( (unsigned int)v19 > (unsigned int)v13 )
        goto LABEL_14;
      if ( (unsigned int)obfs_crc32(v11, (unsigned int)v18 | ((_DWORD)v17 << 8)) != -1 )
        break;
      v21 = (unsigned __int8)v11[2];
      v13 = v19 - v21 - 6;
      memmove(v16, &v11[v21 + 2], v13);
      v16 += v13;
      v22 = *((int *)v8 + 2) - (unsigned __int64)(unsigned int)v19;
      *((_DWORD *)v8 + 2) = v22;
      memmove(v11, &v11[(unsigned int)v19], v22);
      LODWORD(v13) = *((_DWORD *)v8 + 2);
      if ( (int)v13 < 3 )
        goto LABEL_14;
    }
    free(v15);
    *((_DWORD *)v8 + 2) = 0;
    return 4294967293LL;
  }
  return v25;
}
