// _auth_sha1_v2_client_post_decrypt @ 0x10049c540
__int64 __fastcall auth_sha1_v2_client_post_decrypt(__int64 a1, void **a2, int a3, size_t *a4)
{
  void *v7; // x22
  __int64 v8; // x23
  size_t v9; // x25
  unsigned __int8 *v10; // x24
  size_t v11; // x27
  _BYTE *v12; // x0
  _BYTE *v13; // x20
  _BYTE *v14; // x25
  unsigned __int8 *v15; // x28
  unsigned __int64 v16; // x8
  __int64 v17; // x9
  unsigned __int64 v18; // x26
  unsigned int v20; // w8
  int v21; // w27
  __int64 v22; // x8
  void *v23; // x0
  size_t v24; // x1
  __int64 v25; // x24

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
LABEL_14:
    v25 = v14 - v13;
    if ( *(_DWORD *)a4 < (int)v14 - (int)v13 )
    {
      v23 = *a2;
      v24 = 2 * (int)v25;
      *a4 = v24;
      v7 = realloc(v23, v24);
      *a2 = v7;
    }
    memmove(v7, v13, (int)v25);
  }
  else
  {
    v15 = v10 + 2;
    v14 = v12;
    while ( 1 )
    {
      v16 = *v10;
      v17 = v10[1];
      v18 = v17 | (v16 << 8);
      if ( v16 > 0x1F || (unsigned int)v18 < 7 )
      {
        v25 = 4294967294LL;
        goto LABEL_19;
      }
      if ( (unsigned int)v18 > (unsigned int)v11 )
        goto LABEL_14;
      if ( !(unsigned int)obfs_checkadler32(v10, v17 | (v16 << 8)) )
        break;
      v20 = *v15;
      if ( v20 == 255 )
        v20 = __rev16(*(unsigned __int16 *)(v10 + 3));
      v21 = v18 - v20 - 6;
      memmove(v14, &v15[v20], v21);
      v14 += v21;
      v22 = *(int *)(v8 + 4);
      *(_DWORD *)(v8 + 4) = v22 - v18;
      memmove(v10, &v10[(unsigned int)v18], v22 - v18);
      LODWORD(v11) = *(_DWORD *)(v8 + 4);
      if ( (int)v11 < 3 )
        goto LABEL_14;
    }
    v25 = 4294967293LL;
LABEL_19:
    *(_DWORD *)(v8 + 4) = 0;
  }
  free(v13);
  return v25;
}
