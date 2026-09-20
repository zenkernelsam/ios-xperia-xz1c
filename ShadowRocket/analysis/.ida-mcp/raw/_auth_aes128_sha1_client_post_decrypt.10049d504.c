// _auth_aes128_sha1_client_post_decrypt @ 0x10049d504
__int64 __fastcall auth_aes128_sha1_client_post_decrypt(__int64 a1, const void **a2, int a3, size_t *a4)
{
  void *v7; // x22
  __int64 v8; // x24
  size_t v9; // x23
  unsigned __int8 *v10; // x25
  size_t v11; // x28
  size_t v12; // x23
  size_t v13; // x26
  char *v14; // x19
  char *v15; // x27
  unsigned __int8 *v16; // x20
  unsigned __int64 v17; // x8
  unsigned __int64 v18; // x22
  int v20; // w8
  int v21; // w23
  __int64 v22; // x8
  void *v23; // x21
  void *v24; // x0
  void *v25; // x0
  size_t v26; // x1
  __int64 v27; // x24
  void **v29; // [xsp+0h] [xbp-90h]
  void *v30; // [xsp+8h] [xbp-88h]
  size_t *v31; // [xsp+10h] [xbp-80h]
  void *v32; // [xsp+18h] [xbp-78h]
  unsigned __int16 v33[10]; // [xsp+24h] [xbp-6Ch] BYREF

  v7 = (void *)*a2;
  v8 = *(_QWORD *)(a1 + 72);
  v9 = a3;
  if ( !(unsigned int)sub_10049BBD4(v8, a3) )
    return 0xFFFFFFFFLL;
  v30 = v7;
  v31 = a4;
  v29 = (void **)a2;
  v10 = *(unsigned __int8 **)(v8 + 16);
  memmove(&v10[*(int *)(v8 + 4)], v7, v9);
  v11 = *(int *)(v8 + 4) + (__int64)a3;
  *(_DWORD *)(v8 + 4) = v11;
  v12 = *(int *)(v8 + 52);
  v13 = v12 + 4;
  v14 = (char *)malloc(v12 + 4);
  memcpy(v14, *(const void **)(v8 + 40), v12);
  v15 = (char *)malloc(v11);
  v32 = v15;
  if ( (int)v11 < 5 )
  {
LABEL_15:
    v23 = v32;
    v27 = v15 - (_BYTE *)v32;
    v24 = v30;
    if ( *(_DWORD *)v31 < (int)v15 - (int)v32 )
    {
      v25 = *v29;
      v26 = 2 * (int)v27;
      *v31 = v26;
      v24 = realloc(v25, v26);
      *v29 = v24;
    }
    memmove(v24, v32, (int)v27);
  }
  else
  {
    v16 = v10 + 4;
    while ( 1 )
    {
      *(_DWORD *)&v14[v13 - 4] = *(_DWORD *)(v8 + 24);
      (*(void (__fastcall **)(unsigned __int16 *, unsigned __int8 *, __int64, char *, size_t))(v8 + 56))(
        v33,
        v10,
        2,
        v14,
        v13);
      if ( v33[0] != *((unsigned __int16 *)v10 + 1) )
      {
        *(_DWORD *)(v8 + 4) = 0;
        v27 = 4294967294LL;
        goto LABEL_21;
      }
      v17 = v10[1];
      v18 = *v10 | (v17 << 8);
      if ( v17 > 0x1F || (unsigned int)v18 <= 7 )
      {
        *(_DWORD *)(v8 + 4) = 0;
        v27 = 4294967293LL;
        goto LABEL_21;
      }
      if ( (int)v18 > *(_DWORD *)(v8 + 4) )
        goto LABEL_15;
      (*(void (__fastcall **)(unsigned __int16 *, unsigned __int8 *, _QWORD, char *, size_t))(v8 + 56))(
        v33,
        v10,
        (unsigned int)(v18 - 4),
        v14,
        v13);
      if ( *(_DWORD *)v33 != *(_DWORD *)&v10[(unsigned int)v18 - 4] )
        break;
      ++*(_DWORD *)(v8 + 24);
      v20 = *v16;
      if ( v20 == 255 )
        v20 = *(unsigned __int16 *)(v10 + 5);
      v21 = v18 - v20 - 8;
      memmove(v15, &v16[v20], v21);
      v15 += v21;
      v22 = *(int *)(v8 + 4);
      *(_DWORD *)(v8 + 4) = v22 - v18;
      memmove(v10, &v10[(unsigned int)v18], v22 - v18);
      if ( *(int *)(v8 + 4) < 5 )
        goto LABEL_15;
    }
    *(_DWORD *)(v8 + 4) = 0;
    v27 = 4294967292LL;
LABEL_21:
    v23 = v32;
  }
  free(v23);
  free(v14);
  return v27;
}
