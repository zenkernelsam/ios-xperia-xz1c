// _verify_simple_client_pre_encrypt @ 0x1004a22cc
signed __int64 __fastcall verify_simple_client_pre_encrypt(__int64 a1, void **a2, int a3, size_t *a4)
{
  int v5; // w25
  char *v7; // x22
  _BYTE *v8; // x0
  _BYTE *v9; // x19
  unsigned int v10; // w27
  char *v11; // x24
  char *v12; // x23
  char v13; // w0
  __int64 v14; // x25
  bool v15; // cc
  char *v16; // x8
  signed __int64 v17; // x23
  void *v18; // x0
  size_t v19; // x1

  v5 = a3;
  v7 = (char *)*a2;
  v8 = malloc(2 * a3 + 32);
  v9 = v8;
  if ( v5 < 2001 )
  {
    v11 = v7;
    v12 = v8;
    v16 = v8;
    if ( v5 < 1 )
      goto LABEL_7;
  }
  else
  {
    v10 = v5;
    v11 = v7;
    v12 = v8;
    do
    {
      v13 = xorshift128plus();
      v14 = (v13 & 0xFu) + 2007;
      *v12 = 7;
      v12[1] = (v13 & 0xF) - 41;
      v12[2] = (v13 & 0xF) + 1;
      memmove(&v12[(v13 & 0xF) + 3], v11, 0x7D0u);
      obfs_fillcrc32(v12, v14);
      v12 += v14;
      v11 += 2000;
      v5 = v10 - 2000;
      v15 = v10 > 0xFA0;
      v10 -= 2000;
    }
    while ( v15 );
  }
  v16 = &v12[(int)verify_simple_pack_data(v11, v5, v12)];
LABEL_7:
  v17 = v16 - v9;
  if ( *(_DWORD *)a4 < (int)v16 - (int)v9 )
  {
    v18 = *a2;
    v19 = 2 * (int)v17;
    *a4 = v19;
    v7 = (char *)realloc(v18, v19);
    *a2 = v7;
  }
  memmove(v7, v9, (int)v17);
  free(v9);
  return v17;
}
