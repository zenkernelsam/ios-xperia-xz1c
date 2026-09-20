// _auth_chain_a_client_pre_encrypt @ 0x10049f7dc
__int64 __fastcall auth_chain_a_client_pre_encrypt(__int64 a1, void **a2, int a3, size_t *a4)
{
  char *v4; // x23
  void *v8; // x24
  _DWORD *v9; // x21
  char *v10; // x0
  _BYTE *v11; // x22
  char *v12; // x26
  __int64 v13; // x27
  int v14; // w28
  __int64 v15; // x28
  unsigned __int64 i; // x23
  signed __int64 v17; // x25
  void *v18; // x0
  size_t v19; // x1

  v4 = *(char **)(a1 + 16);
  if ( !v4 )
    return 0xFFFFFFFFLL;
  v8 = *a2;
  v9 = *(_DWORD **)(a1 + 72);
  v10 = (char *)malloc(2 * a3 + 4096);
  v11 = v10;
  v12 = v10;
  v13 = (__int64)v8;
  v14 = a3;
  if ( a3 >= 1 )
  {
    v12 = v10;
    v13 = (__int64)v8;
    v14 = a3;
    if ( !*v9 )
    {
      if ( (unsigned int)a3 >= 0x4B0 )
        v15 = 1200;
      else
        v15 = (unsigned int)a3;
      v12 = &v10[(int)auth_chain_a_pack_auth_data(v4, a1, (__int64)v9, (__int64)v8, v15, (__int64)v10)];
      v13 = (__int64)v8 + v15;
      v14 = a3 - v15;
      *v9 = 1;
    }
  }
  for ( i = *(unsigned __int16 *)(a1 + 60) - (unsigned __int64)*(unsigned __int16 *)(a1 + 62); v14 > (int)i; v14 -= i )
  {
    v12 += (int)auth_chain_a_pack_data(v13, i, v12, (__int64)v9, a1);
    v13 += i;
  }
  if ( v14 >= 1 )
    v12 += (int)auth_chain_a_pack_data(v13, v14, v12, (__int64)v9, a1);
  v17 = v12 - v11;
  if ( *(_DWORD *)a4 < (int)v12 - (int)v11 )
  {
    v18 = *a2;
    v19 = 2 * (int)v17;
    *a4 = v19;
    v8 = realloc(v18, v19);
    *a2 = v8;
  }
  v9[31] = a3;
  memmove(v8, v11, (int)v17);
  free(v11);
  return v17;
}
