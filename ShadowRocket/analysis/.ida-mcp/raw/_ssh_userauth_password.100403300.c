// _ssh_userauth_password @ 0x100403300
__int64 __fastcall ssh_userauth_password(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        unsigned __int8 *a10)
{
  __int64 v10; // x20
  int v12; // w8
  __int64 v13; // x0
  int v15; // w8
  int v16; // w8
  int v17; // w9
  __int64 v18; // x10
  const char *v19; // x23
  size_t v20; // x24
  const char *v21; // x20
  size_t v22; // x22
  _BYTE *v23; // x0
  _BYTE *v24; // x21
  _BYTE *v25; // x25
  _BYTE *v26; // x8
  __int64 v27; // [xsp+0h] [xbp-50h] BYREF
  unsigned __int8 *v28; // [xsp+8h] [xbp-48h] BYREF

  v10 = 0xFFFFFFFFLL;
  if ( !a1 )
    return v10;
  if ( !a2 )
    return v10;
  if ( !a3 )
    return v10;
  v12 = *(_DWORD *)(a1 + 176);
  if ( (unsigned int)(v12 - 9) > 4 )
    return v10;
  *(_QWORD *)(a1 + 198848) = a2;
  *(_QWORD *)(a1 + 198856) = a3;
  if ( v12 != 10 )
  {
    if ( v12 != 9 )
      goto LABEL_12;
    if ( *(_DWORD *)(a1 + 188) )
    {
LABEL_8:
      *(_DWORD *)(a1 + 176) = 12;
      goto LABEL_17;
    }
    *(_DWORD *)(a1 + 176) = 10;
  }
  v13 = sub_10040326C(a1);
  if ( (_DWORD)v13 )
    return v13;
  v12 = *(_DWORD *)(a1 + 176);
LABEL_12:
  if ( v12 == 13 )
  {
    v10 = sub_1004035F8(a1, &v28, &v27);
    if ( (_DWORD)v10 )
      return v10;
    if ( v27 )
    {
      v15 = *v28;
      switch ( v15 )
      {
        case '5':
          v10 = 4294967294LL;
          v16 = 13;
          goto LABEL_35;
        case '4':
          v10 = 0;
          v16 = 14;
          v17 = 1;
          v18 = 184;
          goto LABEL_33;
        case '3':
          v10 = 4294967289LL;
          v16 = 12;
          v17 = 33;
          v18 = 192;
LABEL_33:
          *(_DWORD *)(a1 + v18) = v17;
LABEL_35:
          *(_DWORD *)(a1 + 176) = v16;
          return v10;
      }
    }
    return 4294967291LL;
  }
  if ( v12 != 12 )
  {
    if ( v12 != 11 )
      return v10;
    v13 = sub_100403594(a1);
    if ( !(_DWORD)v13 )
    {
      *(_DWORD *)(a1 + 188) = 1;
      goto LABEL_8;
    }
    return v13;
  }
LABEL_17:
  v13 = sub_100402188(a1);
  if ( (_DWORD)v13 )
    return v13;
  v13 = sub_1004020BC(a1);
  if ( (_DWORD)v13 )
    return v13;
  v19 = *(const char **)(a1 + 198848);
  v20 = strlen(v19);
  v21 = *(const char **)(a1 + 198856);
  v22 = strlen(v21);
  v23 = malloc(v20 + v22 + 40);
  if ( !v23 )
    return 4294967293LL;
  v24 = v23;
  *v23 = 50;
  v23[1] = BYTE3(v20);
  v23[2] = BYTE2(v20);
  v23[3] = BYTE1(v20);
  v25 = v23 + 5;
  v23[4] = v20;
  memcpy(v23 + 5, v19, v20);
  v26 = &v25[v20];
  *(_DWORD *)v26 = 234881024;
  strcpy(&v25[v20 + 4], "ssh-connection");
  v26[19] = 0;
  *((_WORD *)v26 + 10) = 2048;
  strcpy(&v25[v20 + 22], "password");
  v26[31] = BYTE3(v22);
  v26[32] = BYTE2(v22);
  v26[33] = BYTE1(v22);
  v26[34] = v22;
  memcpy(&v25[v20 + 35], v21, v22);
  v10 = sub_100401CA4(a1, v24, &v25[v20 + 35 + v22] - v24);
  free(v24);
  if ( !(_DWORD)v10 )
  {
    *(_DWORD *)(a1 + 176) = 13;
    return 4294967294LL;
  }
  return v10;
}
