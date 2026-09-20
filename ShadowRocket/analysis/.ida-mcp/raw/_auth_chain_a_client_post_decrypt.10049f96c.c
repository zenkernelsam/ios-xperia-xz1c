// _auth_chain_a_client_post_decrypt @ 0x10049f96c
__int64 __fastcall auth_chain_a_client_post_decrypt(__int64 a1, const void **a2, int a3, size_t *a4)
{
  void *v8; // x26
  __int64 v9; // x22
  int v10; // w8
  int v11; // w20
  unsigned __int8 *v12; // x25
  unsigned __int8 *v13; // x0
  size_t v14; // x19
  size_t v15; // x20
  int v16; // w27
  char *v17; // x24
  _WORD *v18; // x28
  int v19; // w8
  int v20; // w9
  __int64 v21; // x21
  int rand_len; // w0
  int v23; // w8
  __int64 v24; // x20
  int v25; // w26
  unsigned __int64 v27; // x9
  unsigned __int64 v28; // x8
  unsigned __int64 v29; // x8
  __int64 v30; // x8
  __int64 v31; // x8
  void *v32; // x21
  __int64 v33; // x19
  void *v34; // x0
  void *v35; // x0
  size_t v36; // x1
  void **v38; // [xsp+8h] [xbp-98h]
  void *v39; // [xsp+10h] [xbp-90h]
  size_t *v40; // [xsp+18h] [xbp-88h]
  void *v41; // [xsp+20h] [xbp-80h]
  char *v42; // [xsp+28h] [xbp-78h]
  size_t v43; // [xsp+30h] [xbp-70h] BYREF
  __int128 v44; // [xsp+38h] [xbp-68h] BYREF

  v8 = (void *)*a2;
  v9 = *(_QWORD *)(a1 + 72);
  v10 = *(_DWORD *)(v9 + 4);
  v11 = v10 + a3;
  v12 = *(unsigned __int8 **)(v9 + 16);
  if ( v10 + a3 <= *(_DWORD *)(v9 + 8) )
  {
    v40 = a4;
    v38 = (void **)a2;
  }
  else
  {
    v13 = (unsigned __int8 *)realloc(*(void **)(v9 + 16), v11);
    if ( !v13 )
      return 0xFFFFFFFFLL;
    v12 = v13;
    v40 = a4;
    v38 = (void **)a2;
    *(_QWORD *)(v9 + 16) = v13;
    *(_DWORD *)(v9 + 8) = v11;
    v10 = *(_DWORD *)(v9 + 4);
  }
  v39 = v8;
  memmove(&v12[v10], v8, a3);
  v14 = *(int *)(v9 + 4) + (__int64)a3;
  *(_DWORD *)(v9 + 4) = v14;
  v15 = *(int *)(v9 + 52);
  v16 = v15 + 4;
  v17 = (char *)malloc(v15 + 4);
  memcpy(v17, *(const void **)(v9 + 40), v15);
  v18 = malloc(v14);
  v41 = v18;
  if ( (int)v14 < 5 )
  {
LABEL_19:
    v32 = v41;
    v33 = (char *)v18 - (_BYTE *)v41;
    v34 = v39;
    if ( *(_DWORD *)v40 < (int)v18 - (int)v41 )
    {
      v35 = *v38;
      v36 = 2 * (int)v33;
      *v40 = v36;
      v34 = realloc(v35, v36);
      *v38 = v34;
    }
    memmove(v34, v41, (int)v33);
  }
  else
  {
    v42 = &v17[v15];
    while ( 1 )
    {
      memintcopy_lt(v42, *(_DWORD *)(v9 + 24));
      v19 = *(unsigned __int8 *)(v9 + 87) ^ v12[1];
      v20 = *(unsigned __int8 *)(v9 + 86) ^ *v12;
      v21 = v20 | (unsigned int)(v19 << 8);
      rand_len = auth_chain_get_rand_len(v9, a1, v20 | (unsigned int)(v19 << 8), 1);
      v23 = v21 + rand_len;
      if ( (int)v21 + rand_len > 4095 )
      {
        v33 = 4294967294LL;
        goto LABEL_25;
      }
      v24 = v23 + 4LL;
      if ( (int)v24 > *(_DWORD *)(v9 + 4) )
        goto LABEL_19;
      v25 = rand_len;
      ss_md5_hmac_with_key((__int64)&v44, (__int64)v12, v23 + 2, (__int64)v17, v16);
      if ( (unsigned __int16)v44 != *(unsigned __int16 *)&v12[(int)v24 - 2] )
        break;
      if ( v25 < 1 || (_DWORD)v21 == 0 )
      {
        v30 = 2;
      }
      else
      {
        v27 = *(_QWORD *)(v9 + 112);
        v28 = *(_QWORD *)(v9 + 104) ^ (*(_QWORD *)(v9 + 104) << 23);
        v29 = (v27 >> 26) ^ (v28 >> 17) ^ v27 ^ v28;
        *(_QWORD *)(v9 + 104) = v27;
        *(_QWORD *)(v9 + 112) = v29;
        v30 = (int)((v29 + v27) % 0x200000011LL % (unsigned int)v25 + 2);
      }
      aca_crypto_decrypt(v9 + 128, *(_QWORD **)(v9 + 216), (__int64)&v12[v30], v21, (__int64)v18, &v43);
      if ( *(_DWORD *)(v9 + 24) == 1 )
      {
        *(_WORD *)(a1 + 60) = *v18;
        v43 -= 2LL;
        memmove(v18, v18 + 1, v43);
      }
      *(_OWORD *)(v9 + 72) = v44;
      ++*(_DWORD *)(v9 + 24);
      v18 = (_WORD *)((char *)v18 + v43);
      v31 = *(int *)(v9 + 4);
      *(_DWORD *)(v9 + 4) = v31 - v24;
      memmove(v12, &v12[(int)v24], v31 - v24);
      if ( *(int *)(v9 + 4) <= 4 )
        goto LABEL_19;
    }
    v33 = 4294967293LL;
LABEL_25:
    *(_DWORD *)(v9 + 4) = 0;
    v32 = v41;
  }
  free(v32);
  free(v17);
  return v33;
}
