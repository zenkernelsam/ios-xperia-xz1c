// _auth_sha1_pack_auth_data @ 0x10049bca0
__int64 __fastcall auth_sha1_pack_auth_data(_DWORD *a1, __int64 a2, const void *a3, int a4, _BYTE *a5)
{
  char v10; // w0
  char v11; // w25
  __int64 v12; // x27
  int v13; // w26
  int v14; // w20
  unsigned int v15; // w8
  int v16; // w0
  _DWORD *v17; // x8
  _BYTE *v18; // x8
  __int64 v20; // [xsp+4h] [xbp-6Ch] BYREF
  __int16 v21; // [xsp+Ch] [xbp-64h]

  v10 = xorshift128plus();
  v11 = (v10 & 0x7F) + 1;
  v12 = (v10 & 0x7F) + 7LL;
  v13 = v12 + a4;
  v14 = v12 + a4 + 22;
  obfs_fillcrc32to(*(_QWORD *)(a2 + 40), *(unsigned __int16 *)(a2 + 58), a5);
  a5[4] = BYTE1(v14);
  a5[5] = v14;
  a5[6] = v11;
  v15 = a1[2] + 1;
  a1[2] = v15;
  if ( v15 >= 0xFF000001 )
  {
    arc4random_buf(a1, 8u);
    arc4random_buf(a1 + 2, 4u);
    a1[2] &= 0xFFFFFFu;
  }
  v16 = time(0);
  v17 = &a5[v12];
  *v17 = v16;
  v17[1] = *a1;
  v17[2] = a1[2];
  memmove(&a5[v12 + 12], a3, a4);
  ss_sha1_hmac(
    (__int64)&v20,
    (__int64)a5,
    v13 + 12,
    *(_QWORD *)(a2 + 24),
    *(unsigned __int16 *)(a2 + 52),
    *(const void **)(a2 + 40),
    *(unsigned __int16 *)(a2 + 58));
  v18 = &a5[v14];
  *(_QWORD *)(v18 - 10) = v20;
  *((_WORD *)v18 - 1) = v21;
  return (unsigned int)(v13 + 22);
}
