// _auth_simple_client_post_decrypt @ 0x10049ba40
__int64 __fastcall auth_simple_client_post_decrypt(__int64 a1, void **a2, int a3, size_t *a4)
{
  void *v7; // x21
  __int64 v8; // x22
  size_t v9; // x25
  unsigned __int8 *v10; // x24
  size_t v11; // x26
  _BYTE *v12; // x0
  _BYTE *v13; // x23
  _BYTE *v14; // x25
  unsigned __int64 v15; // x8
  __int64 v16; // x9
  unsigned __int64 v17; // x27
  __int64 v19; // x8
  size_t v20; // x2
  void *v21; // x0
  size_t v22; // x1
  signed __int64 v24; // x22

  v7 = *a2;
  v8 = *(_QWORD *)(a1 + 72);
  v9 = a3;
  if ( !(unsigned int)sub_10049BBD4(v8, a3) )
    return 0xFFFFFFFFLL;
  v10 = *(unsigned __int8 **)(v8 + 16);
  memmove(&v10[*(int *)(v8 + 4)], v7, v9);
  v11 = *(int *)(v8 + 4) + (__int64)a3;
  *(_DWORD *)(v8 + 4) = v11;
  v12 = malloc(v11);
  v13 = v12;
  v14 = v12;
  if ( (int)v11 < 3 )
  {
LABEL_12:
    v24 = v14 - v13;
    if ( *(_DWORD *)a4 < (int)v14 - (int)v13 )
    {
      v21 = *a2;
      v22 = 2 * (int)v24;
      *a4 = v22;
      v7 = realloc(v21, v22);
      *a2 = v7;
    }
    memmove(v7, v13, (int)v24);
    free(v13);
  }
  else
  {
    v14 = v12;
    while ( 1 )
    {
      v15 = *v10;
      v16 = v10[1];
      v17 = v16 | (v15 << 8);
      if ( v15 > 0x1F || (unsigned int)v17 <= 6 )
      {
        free(v13);
        *(_DWORD *)(v8 + 4) = 0;
        return 4294967294LL;
      }
      if ( (unsigned int)v17 > (unsigned int)v11 )
        goto LABEL_12;
      if ( (unsigned int)obfs_crc32(v10, v16 | (v15 << 8)) != -1 )
        break;
      v19 = v10[2];
      v11 = v17 - v19 - 6;
      memmove(v14, &v10[v19 + 2], v11);
      v14 += v11;
      v20 = *(int *)(v8 + 4) - (unsigned __int64)(unsigned int)v17;
      *(_DWORD *)(v8 + 4) = v20;
      memmove(v10, &v10[(unsigned int)v17], v20);
      LODWORD(v11) = *(_DWORD *)(v8 + 4);
      if ( (int)v11 < 3 )
        goto LABEL_12;
    }
    free(v13);
    *(_DWORD *)(v8 + 4) = 0;
    return 4294967293LL;
  }
  return v24;
}
