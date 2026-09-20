// _auth_aes128_sha1_client_pre_encrypt @ 0x10049d374
__int64 __fastcall auth_aes128_sha1_client_pre_encrypt(__int64 a1, void **a2, int a3, size_t *a4)
{
  int *v4; // x28
  char *v8; // x24
  _DWORD *v9; // x21
  char *v10; // x0
  _BYTE *v11; // x22
  char *v12; // x26
  char *v13; // x27
  int v14; // w1
  __int64 v15; // x23
  unsigned int v16; // w23
  bool v17; // cc
  signed __int64 v18; // x25
  void *v19; // x0
  size_t v20; // x1

  v4 = *(int **)(a1 + 16);
  if ( !v4 )
    return 0xFFFFFFFFLL;
  v8 = (char *)*a2;
  v9 = *(_DWORD **)(a1 + 72);
  v10 = (char *)malloc(2 * a3 + 4096);
  v11 = v10;
  v12 = v10;
  if ( a3 >= 1 )
  {
    v12 = v10;
    v13 = v8;
    v14 = a3;
    if ( !*v9 )
    {
      if ( (unsigned int)a3 >= 0x4B0 )
        v15 = 1200;
      else
        v15 = (unsigned int)a3;
      v12 = &v10[(int)auth_aes128_sha1_pack_auth_data(v4, a1, (__int64)v9, v8, v15, (__int64)v10)];
      v13 = &v8[v15];
      v14 = a3 - v15;
      *v9 = 1;
    }
    if ( v14 >= 2001 )
    {
      v16 = v14;
      do
      {
        v12 += (int)auth_aes128_sha1_pack_data(v13, 2000, a3, v12, (__int64)v9, a1);
        v13 += 2000;
        v14 = v16 - 2000;
        v17 = v16 > 0xFA0;
        v16 -= 2000;
      }
      while ( v17 );
      goto LABEL_14;
    }
    if ( v14 >= 1 )
LABEL_14:
      v12 += (int)auth_aes128_sha1_pack_data(v13, v14, a3, v12, (__int64)v9, a1);
  }
  v18 = v12 - v11;
  if ( *(_DWORD *)a4 < (int)v12 - (int)v11 )
  {
    v19 = *a2;
    v20 = 2 * (int)v18;
    *a4 = v20;
    v8 = (char *)realloc(v19, v20);
    *a2 = v8;
  }
  v9[19] = a3;
  memmove(v8, v11, (int)v18);
  free(v11);
  return v18;
}
