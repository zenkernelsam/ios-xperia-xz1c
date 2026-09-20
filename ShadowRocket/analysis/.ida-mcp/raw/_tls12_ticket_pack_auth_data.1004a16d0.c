// _tls12_ticket_pack_auth_data @ 0x1004a16d0
__int64 __fastcall tls12_ticket_pack_auth_data(_OWORD *a1, __int64 a2, __int64 a3)
{
  size_t v6; // x22
  char *v7; // x24
  char *v8; // x8
  __int128 v9; // q1
  __int64 v10; // x20

  *(_DWORD *)a3 = bswap32(time(0));
  arc4random_buf((void *)(a3 + 4), 0x12u);
  v6 = *(unsigned __int16 *)(a2 + 58);
  v7 = (char *)malloc(v6 + 52);
  memcpy(v7, *(const void **)(a2 + 40), v6);
  v8 = &v7[v6];
  v9 = a1[1];
  *(_OWORD *)v8 = *a1;
  *((_OWORD *)v8 + 1) = v9;
  v10 = (__int64)&v7[v6 + 32];
  ss_sha1_hmac_with_key(v10, a3, 22, (__int64)v7, v6 + 32);
  *(_QWORD *)(a3 + 22) = *(_QWORD *)v10;
  *(_WORD *)(a3 + 30) = *(_WORD *)(v10 + 8);
  free(v7);
  return 32;
}
