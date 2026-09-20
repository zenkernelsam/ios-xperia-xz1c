// _auth_sha1_v4_client_post_decrypt @ 0x10049cb20
__int64 __fastcall auth_sha1_v4_client_post_decrypt(__int64 a1, void **a2, int a3, size_t *a4)
{
  void *v7; // x22
  __int64 v8; // x23
  size_t v9; // x25
  unsigned __int8 *v10; // x24
  size_t v11; // x26
  _BYTE *v12; // x0
  _BYTE *v13; // x19
  _BYTE *v14; // x25
  unsigned __int8 *v15; // x27
  unsigned __int64 v16; // x8
  unsigned __int64 v17; // x26
  unsigned int v19; // w8
  int v20; // w28
  __int64 v21; // x8
  void *v22; // x0
  size_t v23; // x1
  __int64 v25; // x23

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
  if ( (int)v11 < 5 )
  {
LABEL_15:
    v25 = v14 - v13;
    if ( *(_DWORD *)a4 < (int)v14 - (int)v13 )
    {
      v22 = *a2;
      v23 = 2 * (int)v25;
      *a4 = v23;
      v7 = realloc(v22, v23);
      *a2 = v7;
    }
    memmove(v7, v13, (int)v25);
  }
  else
  {
    v15 = v10 + 4;
    v14 = v12;
    while ( 1 )
    {
      if ( *((unsigned __int16 *)v10 + 1) != (unsigned __int16)obfs_crc32(v10, 2) )
      {
        *(_DWORD *)(v8 + 4) = 0;
        v25 = 4294967294LL;
        goto LABEL_18;
      }
      v16 = *v10;
      v17 = v10[1] | (v16 << 8);
      if ( v16 > 0x1F || (unsigned int)v17 <= 6 )
      {
        *(_DWORD *)(v8 + 4) = 0;
        v25 = 4294967293LL;
        goto LABEL_18;
      }
      if ( (int)v17 > *(_DWORD *)(v8 + 4) )
        goto LABEL_15;
      if ( !(unsigned int)obfs_checkadler32(v10, v17) )
        break;
      v19 = *v15;
      if ( v19 == 255 )
        v19 = __rev16(*(unsigned __int16 *)(v10 + 5));
      v20 = v17 - v19 - 8;
      memmove(v14, &v15[v19], v20);
      v14 += v20;
      v21 = *(int *)(v8 + 4);
      *(_DWORD *)(v8 + 4) = v21 - v17;
      memmove(v10, &v10[(unsigned int)v17], v21 - v17);
      if ( *(int *)(v8 + 4) < 5 )
        goto LABEL_15;
    }
    *(_DWORD *)(v8 + 4) = 0;
    v25 = 4294967292LL;
  }
LABEL_18:
  free(v13);
  return v25;
}
