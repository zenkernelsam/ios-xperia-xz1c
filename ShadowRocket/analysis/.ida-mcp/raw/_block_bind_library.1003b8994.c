// _block_bind_library @ 0x1003b8994
__int64 __fastcall block_bind_library(__int64 *a1, __int64 a2, __int64 a3, __int64 a4, int a5, char *__s)
{
  unsigned int v11; // w22
  int v12; // w25
  char *v13; // x0
  char *v14; // x23
  __int64 v15; // x26
  __int64 v16; // x27
  const char *v17; // x24
  size_t v18; // x0
  char *v19; // x25
  char *v20; // x0
  __int64 v21; // x5
  _BYTE v23[4]; // [xsp+Ch] [xbp-54h] BYREF

  v11 = a5 | 0x400;
  if ( __s )
    v12 = strlen(__s);
  else
    v12 = 0;
  v13 = (char *)jv_mem_alloc(v12 + 3);
  v14 = v13;
  *v13 = 0;
  if ( __s && *__s )
  {
    strcpy(v13, __s);
    strcpy(&v14[v12], "::");
    v12 += 2;
  }
  if ( !(unsigned int)block_has_only_binders(a1, a2, v11) )
    sub_100522810();
  if ( a2 )
  {
    v15 = v12;
    v16 = v12 + 1LL;
    do
    {
      v17 = *(const char **)(a2 + 88);
      v18 = strlen(v17);
      v19 = (char *)jv_mem_alloc(v16 + v18);
      v20 = strcpy(v19, v14);
      strcpy(&v20[v15], *(const char **)(a2 + 88));
      if ( (*((_DWORD *)opcode_describe(*(_DWORD *)(a2 + 16)) + 4) & 6) != 0 )
        v21 = 1028;
      else
        v21 = v11;
      *(_QWORD *)(a2 + 88) = v19;
      sub_1003BB900(v23, a2, a2, a3, a4, v21, 0);
      *(_QWORD *)(a2 + 88) = v17;
      free(v19);
      a2 = *(_QWORD *)(a2 + 8);
    }
    while ( a2 );
  }
  free(v14);
  return a3;
}
