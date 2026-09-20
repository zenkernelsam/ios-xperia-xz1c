// _auth_sha1_v2_pack_auth_data @ 0x10049c1e4
__int64 __fastcall auth_sha1_v2_pack_auth_data(_DWORD *a1, __int64 a2, const void *a3, int a4, __int64 a5)
{
  unsigned __int64 v9; // x27
  __int16 v10; // w0
  unsigned int v11; // w22
  unsigned __int64 v12; // x28
  size_t v13; // x25
  _DWORD *v14; // x26
  unsigned int v15; // w8
  unsigned __int64 v16; // x8
  __int64 v17; // x8
  int v19; // [xsp+4h] [xbp-7Ch]
  __int64 v21; // [xsp+14h] [xbp-6Ch] BYREF
  __int16 v22; // [xsp+1Ch] [xbp-64h]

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
  v19 = v9 + 7 + a4;
  v13 = *(unsigned __int16 *)(a2 + 58);
  v14 = malloc(v13 + 12);
  v14[2] = 846618417;
  *(_QWORD *)v14 = *(_QWORD *)"auth_sha1_v2";
  memcpy(v14 + 3, *(const void **)(a2 + 40), v13);
  obfs_fillcrc32to(v14, (unsigned int)(v13 + 12), a5);
  free(v14);
  *(_WORD *)(a5 + 4) = bswap32(v19 + 22) >> 16;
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
  v16 = a5 + v12;
  *(_QWORD *)v16 = *(_QWORD *)a1;
  *(_DWORD *)(v16 + 8) = a1[2];
  memmove((void *)(a5 + v12 + 12), a3, a4);
  ss_sha1_hmac(
    (__int64)&v21,
    a5,
    v19 + 12,
    *(_QWORD *)(a2 + 24),
    *(unsigned __int16 *)(a2 + 52),
    *(const void **)(a2 + 40),
    *(unsigned __int16 *)(a2 + 58));
  v17 = a5 + v19 + 22;
  *(_QWORD *)(v17 - 10) = v21;
  *(_WORD *)(v17 - 2) = v22;
  return (unsigned int)(v19 + 22);
}
