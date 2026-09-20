// _tls12_ticket_auth_client_decode @ 0x1004a1f34
__int64 __fastcall tls12_ticket_auth_client_decode(__int64 a1, void **a2, int a3, size_t *a4, _DWORD *a5)
{
  _OWORD *v5; // x28
  char *v11; // x19
  __int64 v12; // x27
  int v13; // w8
  int v14; // w25
  void *v15; // x0
  __int64 v16; // x22
  char *v17; // x0
  __int64 v18; // x23
  int v19; // w26
  void *v20; // x0
  size_t v21; // x25
  char *v22; // x0
  __int64 v23; // x24
  __int64 v24; // x8
  size_t v25; // x22
  void *v26; // x0
  size_t v27; // x1
  size_t v28; // x2
  size_t v29; // x20
  size_t v30; // x21
  char *v31; // x24
  char *v32; // x8
  __int128 v33; // q0
  char *v34; // x20
  _BOOL4 v36; // w19
  void *__src; // [xsp+8h] [xbp-58h]

  v5 = *(_OWORD **)(a1 + 16);
  if ( !v5 )
    return 0xFFFFFFFFLL;
  v11 = (char *)*a2;
  v12 = *(_QWORD *)(a1 + 72);
  *a5 = 0;
  v13 = *(_DWORD *)(v12 + 20);
  if ( *(_DWORD *)(v12 + 24) != 8 )
  {
    if ( a3 < 43 || v13 )
    {
      v19 = v13 + a3;
      *(_DWORD *)(v12 + 20) = v13 + a3;
      v20 = *(void **)(v12 + 8);
      v21 = v13 + a3;
      if ( v20 )
      {
        v22 = (char *)realloc(v20, v19);
        v19 = *(_DWORD *)(v12 + 20);
        v21 = v19;
      }
      else
      {
        v22 = (char *)malloc(v19);
      }
      *(_QWORD *)(v12 + 8) = v22;
      __src = v22;
      memcpy(&v22[v21 - a3], v11, a3);
      if ( v19 + a3 < 43 )
        return 0;
      if ( *a4 >= v21 )
      {
        memcpy(v11, __src, v21);
        free(*(void **)(v12 + 8));
      }
      else
      {
        free(*a2);
        *a4 = *(int *)(v12 + 20);
        v11 = *(char **)(v12 + 8);
        *a2 = v11;
      }
      *(_QWORD *)(v12 + 8) = 0;
      *(_DWORD *)(v12 + 20) = 0;
    }
    v29 = *(unsigned __int16 *)(a1 + 58);
    v30 = v29 + 32;
    v31 = (char *)malloc(v29 + 52);
    memcpy(v31, *(const void **)(a1 + 40), v29);
    v32 = &v31[v29];
    v33 = v5[1];
    *(_OWORD *)v32 = *v5;
    *((_OWORD *)v32 + 1) = v33;
    v34 = &v31[v29 + 32];
    ss_sha1_hmac_with_key((__int64)&v31[v30], (__int64)(v11 + 11), 22, (__int64)v31, v30);
    v36 = *(_QWORD *)(v11 + 33) != *(_QWORD *)v34
       || *(unsigned __int16 *)(v11 + 41) != (unsigned __int64)*((unsigned __int16 *)v34 + 4);
    free(v31);
    if ( v36 )
      return 4294967292LL;
    v18 = 0;
    *a5 = 1;
    return v18;
  }
  v14 = v13 + a3;
  *(_DWORD *)(v12 + 20) = v13 + a3;
  v15 = *(void **)(v12 + 8);
  v16 = v13 + a3;
  if ( v15 )
  {
    v17 = (char *)realloc(v15, v14);
    v14 = *(_DWORD *)(v12 + 20);
    v16 = v14;
  }
  else
  {
    v17 = (char *)malloc(v14);
  }
  *(_QWORD *)(v12 + 8) = v17;
  memcpy(&v17[v16 - a3], v11, a3);
  if ( v14 < 6 )
    return 0;
  v23 = 0;
  while ( 1 )
  {
    v24 = *(_QWORD *)(v12 + 8);
    if ( *(_BYTE *)v24 != 23 )
      return 4294967294LL;
    v25 = __rev16(*(unsigned __int16 *)(v24 + 3));
    if ( (int)v25 + 5 > (unsigned int)v14 )
      break;
    v18 = (unsigned int)(v25 + v23);
    if ( (int)v18 > *(_DWORD *)a4 )
    {
      v26 = *a2;
      v27 = (unsigned int)(2 * v18);
      *a4 = v27;
      v11 = (char *)realloc(v26, v27);
      *a2 = v11;
      v24 = *(_QWORD *)(v12 + 8);
    }
    memcpy(&v11[(unsigned int)v23], (const void *)(v24 + 5), v25);
    v28 = *(int *)(v12 + 20) - (v25 + 5);
    *(_DWORD *)(v12 + 20) = v28;
    memmove(*(void **)(v12 + 8), (const void *)(*(_QWORD *)(v12 + 8) + (unsigned int)v25 + 5LL), v28);
    v14 = *(_DWORD *)(v12 + 20);
    v23 = (unsigned int)(v25 + v23);
    if ( v14 <= 5 )
      return v18;
  }
  return v23;
}
