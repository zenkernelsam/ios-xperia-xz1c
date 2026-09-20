// _auth_aes128_sha1_client_udp_pre_encrypt @ 0x10049d770
size_t __fastcall auth_aes128_sha1_client_udp_pre_encrypt(__int64 a1, void **a2, int a3, size_t *a4)
{
  void *v8; // x23
  __int64 v9; // x28
  size_t v10; // x25
  size_t v11; // x19
  char *v12; // x21
  const char *v13; // x27
  int v14; // w8
  int v15; // w9
  int v16; // t1
  size_t v17; // x0
  void *v18; // x0
  size_t v19; // x0
  size_t v20; // x27
  void *v21; // x0
  void *v22; // x0
  size_t v23; // x1
  void *v25; // [xsp+0h] [xbp-80h]
  int v26[5]; // [xsp+14h] [xbp-6Ch] BYREF

  v8 = *a2;
  v9 = *(_QWORD *)(a1 + 72);
  v10 = a3;
  v11 = a3 + 8LL;
  v12 = (char *)malloc(v11);
  if ( !*(_QWORD *)(v9 + 40) )
  {
    v13 = *(const char **)(a1 + 8);
    if ( !v13 )
      goto LABEL_11;
    v14 = *(unsigned __int8 *)v13;
    if ( !*v13 )
      goto LABEL_11;
    if ( (unsigned int)(v14 - 48) > 9 )
    {
      v15 = 0;
    }
    else
    {
      v15 = 0;
      do
      {
        v15 = 10 * v15 + v14 - 48;
        v16 = *(unsigned __int8 *)++v13;
        v14 = v16;
      }
      while ( (unsigned int)(v16 - 48) < 0xA );
    }
    if ( v14 != 58 )
      goto LABEL_11;
    v17 = *(int *)(v9 + 72);
    *(_DWORD *)(v9 + 48) = v15;
    *(_DWORD *)(v9 + 52) = v17;
    v18 = malloc(v17);
    *(_QWORD *)(v9 + 40) = v18;
    v25 = v18;
    v19 = strlen(v13 + 1);
    (*(void (__fastcall **)(void *, unsigned __int8 *, size_t))(v9 + 64))(v25, (unsigned __int8 *)v13 + 1, v19);
    if ( !*(_QWORD *)(v9 + 40) )
    {
LABEL_11:
      arc4random_buf((void *)(v9 + 48), 4u);
      v20 = *(unsigned __int16 *)(a1 + 58);
      *(_DWORD *)(v9 + 52) = v20;
      v21 = malloc(v20);
      *(_QWORD *)(v9 + 40) = v21;
      memcpy(v21, *(const void **)(a1 + 40), v20);
    }
  }
  memmove(v12, v8, v10);
  *(_DWORD *)&v12[v10] = *(_DWORD *)(v9 + 48);
  (*(void (__fastcall **)(int *, char *, _QWORD, _QWORD, _QWORD))(v9 + 56))(
    v26,
    v12,
    (unsigned int)(a3 + 4),
    *(_QWORD *)(v9 + 40),
    *(unsigned int *)(v9 + 52));
  *(_DWORD *)&v12[v11 - 4] = v26[0];
  if ( (int)v11 > *(_DWORD *)a4 )
  {
    v22 = *a2;
    v23 = 2 * (int)v11;
    *a4 = v23;
    v8 = realloc(v22, v23);
    *a2 = v8;
  }
  memmove(v8, v12, v11);
  free(v12);
  return v11;
}
