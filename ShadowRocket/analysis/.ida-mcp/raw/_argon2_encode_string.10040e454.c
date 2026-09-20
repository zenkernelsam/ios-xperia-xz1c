// _argon2_encode_string @ 0x10040e454
__int64 __fastcall argon2_encode_string(char *a1, unsigned __int64 a2, __int64 a3, int a4)
{
  __int64 v7; // x24
  __int64 v8; // x23
  __int64 v9; // x20
  unsigned __int64 v10; // x22
  size_t v11; // x0
  unsigned __int64 v12; // x24
  size_t v13; // x20
  char *v14; // x21
  char *v15; // x21
  size_t v16; // x0
  unsigned __int64 v17; // x23
  size_t v18; // x20
  char *v19; // x21
  char *v20; // x21
  size_t v21; // x23
  size_t v22; // x0
  bool v23; // cc
  unsigned __int64 v24; // x23
  size_t v25; // x20
  char *v26; // x21
  char *v27; // x21
  size_t v28; // x0
  unsigned __int64 v29; // x22
  size_t v30; // x20
  char *v31; // x21
  char *v32; // x21
  const char *v33; // x21
  size_t v34; // x0
  unsigned __int64 v35; // x8
  char *v36; // x0
  char __s[11]; // [xsp+Dh] [xbp-43h] BYREF

  if ( a4 == 1 )
  {
    if ( a2 < 0xC )
      return 4294967265LL;
    strcpy(a1, "$argon2i$v=");
    v7 = -11;
    v8 = 11;
  }
  else
  {
    if ( a4 != 2 || a2 < 0xD )
      return 4294967265LL;
    strcpy(a1, "$argon2id$v=");
    v7 = -12;
    v8 = 12;
  }
  v9 = argon2_validate_inputs(a3);
  if ( (_DWORD)v9 )
    return v9;
  v10 = v7 + a2;
  sub_10040E6D4(__s);
  v11 = strlen(__s);
  v12 = v10 - v11;
  if ( v10 <= v11 )
    return 4294967265LL;
  v13 = v11;
  v14 = &a1[v8];
  memcpy(v14, __s, v11 + 1);
  if ( v12 < 4 )
    return 4294967265LL;
  v15 = &v14[v13];
  *(_DWORD *)v15 = 4025636;
  sub_10040E6D4(__s);
  v16 = strlen(__s);
  v17 = v12 - 3 - v16;
  if ( v12 - 3 <= v16 )
    return 4294967265LL;
  v18 = v16;
  v19 = v15 + 3;
  memcpy(v19, __s, v16 + 1);
  if ( v17 < 4 )
    return 4294967265LL;
  v20 = &v19[v18];
  *(_DWORD *)v20 = 4027436;
  v21 = v17 - 3;
  sub_10040E6D4(__s);
  v22 = strlen(__s);
  v23 = v21 > v22;
  v24 = v21 - v22;
  if ( !v23 )
    return 4294967265LL;
  v25 = v22;
  v26 = v20 + 3;
  memcpy(v26, __s, v22 + 1);
  if ( v24 < 4 )
    return 4294967265LL;
  v27 = &v26[v25];
  *(_DWORD *)v27 = 4026412;
  sub_10040E6D4(__s);
  v28 = strlen(__s);
  v29 = v24 - 3 - v28;
  if ( v24 - 3 <= v28 )
    return 4294967265LL;
  v30 = v28;
  v31 = v27 + 3;
  memcpy(v31, __s, v28 + 1);
  if ( v29 < 2 )
    return 4294967265LL;
  v32 = &v31[v30];
  *(_WORD *)v32 = 36;
  v33 = v32 + 1;
  if ( !sodium_bin2base64((__int64)v33, v29 - 1, *(_QWORD *)(a3 + 32), *(unsigned int *)(a3 + 40), 3u) )
    return 4294967265LL;
  v34 = strlen(v33);
  v35 = v29 - 1 - v34;
  v9 = 4294967265LL;
  if ( v35 >= 2 )
  {
    v36 = (char *)&v33[v34];
    *(_WORD *)v36 = 36;
    if ( sodium_bin2base64((__int64)(v36 + 1), v35 - 1, *(_QWORD *)a3, *(unsigned int *)(a3 + 8), 3u) )
      return 0;
    else
      return 4294967265LL;
  }
  return v9;
}
