// _auth_simple_client_pre_encrypt @ 0x10049b8a0
__int64 __fastcall auth_simple_client_pre_encrypt(__int64 a1, void **a2, __int64 a3, size_t *a4)
{
  __int64 v5; // x24
  char *v8; // x22
  _DWORD *v9; // x27
  _BYTE *v10; // x0
  _BYTE *v11; // x20
  _BYTE *v12; // x23
  char *v13; // x25
  __int64 v14; // x23
  int head_size; // w0
  int v16; // w26
  unsigned int v17; // w27
  char v18; // w0
  bool v19; // cc
  void *v20; // x0
  size_t v21; // x1

  if ( !*(_QWORD *)(a1 + 16) )
    return 0xFFFFFFFFLL;
  v5 = a3;
  v8 = (char *)*a2;
  v9 = *(_DWORD **)(a1 + 72);
  v10 = malloc(2 * (int)a3 + 64);
  v11 = v10;
  v12 = v10;
  if ( (int)v5 >= 1 )
  {
    if ( *v9 )
    {
      v12 = v10;
      v13 = v8;
    }
    else
    {
      head_size = get_head_size(v8, v5, 30);
      if ( head_size >= (int)v5 )
        v16 = v5;
      else
        v16 = head_size;
      v12 = &v11[(int)auth_simple_pack_auth_data(*(_DWORD **)(a1 + 16), v8, v16, v11)];
      v13 = &v8[v16];
      LODWORD(v5) = v5 - v16;
      *v9 = 1;
    }
    if ( (int)v5 >= 2001 )
    {
      v17 = v5;
      do
      {
        v18 = xorshift128plus();
        v5 = (v18 & 0xFu) + 2007;
        *v12 = 7;
        v12[1] = (v18 & 0xF) - 41;
        v12[2] = (v18 & 0xF) + 1;
        memmove(&v12[(v18 & 0xF) + 3], v13, 0x7D0u);
        obfs_fillcrc32(v12, v5);
        v12 += v5;
        v13 += 2000;
        LODWORD(v5) = v17 - 2000;
        v19 = v17 > 0xFA0;
        v17 -= 2000;
      }
      while ( v19 );
      goto LABEL_15;
    }
    if ( (int)v5 >= 1 )
LABEL_15:
      v12 += (int)auth_simple_pack_data(v13, v5, v12);
  }
  v14 = v12 - v11;
  if ( *(_DWORD *)a4 < (int)v14 )
  {
    v20 = *a2;
    v21 = 2 * (int)v14;
    *a4 = v21;
    v8 = (char *)realloc(v20, v21);
    *a2 = v8;
  }
  memmove(v8, v11, (int)v14);
  free(v11);
  return v14;
}
