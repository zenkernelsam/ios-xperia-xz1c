// _auth_sha1_v4_client_pre_encrypt @ 0x10049c978
__int64 __fastcall auth_sha1_v4_client_pre_encrypt(__int64 a1, void **a2, __int64 a3, size_t *a4)
{
  __int64 v5; // x23
  char *v8; // x22
  _DWORD *v9; // x27
  void *v10; // x0
  void *v11; // x20
  __int64 v12; // x24
  char *v13; // x25
  __int64 v14; // x23
  int head_size; // w0
  int v16; // w26
  unsigned int v17; // w28
  bool v18; // cc
  void *v19; // x0
  size_t v20; // x1

  if ( !*(_QWORD *)(a1 + 16) )
    return 0xFFFFFFFFLL;
  v5 = a3;
  v8 = (char *)*a2;
  v9 = *(_DWORD **)(a1 + 72);
  v10 = malloc(2 * (int)a3 + 4096);
  v11 = v10;
  v12 = (__int64)v10;
  if ( (int)v5 >= 1 )
  {
    if ( *v9 )
    {
      v12 = (__int64)v10;
      v13 = v8;
    }
    else
    {
      head_size = get_head_size(v8, v5, 30);
      if ( head_size >= (int)v5 )
        v16 = v5;
      else
        v16 = head_size;
      v12 = (__int64)v11 + (int)auth_sha1_v4_pack_auth_data(*(_DWORD **)(a1 + 16), a1, v8, v16, (__int64)v11);
      v13 = &v8[v16];
      LODWORD(v5) = v5 - v16;
      *v9 = 1;
    }
    if ( (int)v5 >= 2001 )
    {
      v17 = v5;
      do
      {
        *(_WORD *)v12 = -9977;
        *(_WORD *)(v12 + 2) = obfs_crc32(v12, 2);
        *(_BYTE *)(v12 + 4) = 1;
        memmove((void *)(v12 + 5), v13, 0x7D0u);
        obfs_filladler32(v12, 2009);
        v12 += 2009;
        v13 += 2000;
        LODWORD(v5) = v17 - 2000;
        v18 = v17 > 0xFA0;
        v17 -= 2000;
      }
      while ( v18 );
      goto LABEL_15;
    }
    if ( (int)v5 >= 1 )
LABEL_15:
      v12 += (int)auth_sha1_v4_pack_data(v13, v5, v12);
  }
  v14 = v12 - (_QWORD)v11;
  if ( *(_DWORD *)a4 < (int)v12 - (int)v11 )
  {
    v19 = *a2;
    v20 = 2 * (int)v14;
    *a4 = v20;
    v8 = (char *)realloc(v19, v20);
    *a2 = v8;
  }
  memmove(v8, v11, (int)v14);
  free(v11);
  return v14;
}
