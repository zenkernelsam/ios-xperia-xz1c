// _auth_sha1_v4_pack_auth_data @ 0x10049c790
__int64 __fastcall auth_sha1_v4_pack_auth_data(_DWORD *a1, __int64 a2, const void *a3, int a4, __int64 a5)
{
  unsigned __int64 v9; // x27
  __int16 v10; // w0
  unsigned int v11; // w22
  unsigned __int64 v12; // x28
  char *v13; // x25
  int v14; // w26
  unsigned int v15; // w8
  int v16; // w0
  _DWORD *v17; // x8
  __int64 v18; // x8
  int v20; // [xsp+4h] [xbp-7Ch]
  __int64 v22; // [xsp+14h] [xbp-6Ch] BYREF
  __int16 v23; // [xsp+1Ch] [xbp-64h]

  if ( a4 <= 1300 )
  {
    v10 = xorshift128plus();
    if ( a4 >= 401 )
      v9 = v10 & 0x7F;
    else
      v9 = v10 & 0x3FF;
  }
  else
  {
    v9 = 0;
  }
  v11 = v9 + 1;
  v12 = v9 + 7;
  v20 = v9 + 7 + a4;
  v13 = (char *)malloc(*(unsigned __int16 *)(a2 + 58) + 14LL);
  *(_BYTE *)a5 = (unsigned __int16)(v20 + 22) >> 8;
  *v13 = (unsigned __int16)(v20 + 22) >> 8;
  *(_BYTE *)(a5 + 1) = v20 + 22;
  v13[1] = v20 + 22;
  *(_DWORD *)(v13 + 10) = 880172849;
  *(_QWORD *)(v13 + 2) = *(_QWORD *)"auth_sha1_v4";
  v14 = *(unsigned __int16 *)(a2 + 58);
  memcpy(v13 + 14, *(const void **)(a2 + 40), *(unsigned __int16 *)(a2 + 58));
  obfs_fillcrc32to(v13, (unsigned int)(v14 + 14), a5 + 2);
  free(v13);
  if ( v9 > 0x7E )
  {
    *(_WORD *)(a5 + 7) = __rev16(v11);
    LOBYTE(v11) = -1;
  }
  *(_BYTE *)(a5 + 6) = v11;
  v15 = a1[2] + 1;
  a1[2] = v15;
  if ( v15 >= 0xFF000001 )
  {
    arc4random_buf(a1, 8u);
    arc4random_buf(a1 + 2, 4u);
    a1[2] &= 0xFFFFFFu;
  }
  v16 = time(0);
  v17 = (_DWORD *)(a5 + v12);
  *v17 = v16;
  v17[1] = *a1;
  v17[2] = a1[2];
  memmove((void *)(a5 + v12 + 12), a3, a4);
  ss_sha1_hmac(
    (__int64)&v22,
    a5,
    v20 + 12,
    *(_QWORD *)(a2 + 24),
    *(unsigned __int16 *)(a2 + 52),
    *(const void **)(a2 + 40),
    *(unsigned __int16 *)(a2 + 58));
  v18 = a5 + v20 + 22;
  *(_QWORD *)(v18 - 10) = v22;
  *(_WORD *)(v18 - 2) = v23;
  return (unsigned int)(v20 + 22);
}
