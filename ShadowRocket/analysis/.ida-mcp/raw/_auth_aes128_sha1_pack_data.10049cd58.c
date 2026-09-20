// _auth_aes128_sha1_pack_data @ 0x10049cd58
__int64 __fastcall auth_aes128_sha1_pack_data(const void *a1, int a2, int a3, _WORD *a4, __int64 a5, __int64 a6)
{
  unsigned int rand_len; // w24
  size_t v11; // x22
  __int64 v12; // x20
  size_t v13; // x25
  char *v14; // x23
  int v16; // [xsp+0h] [xbp-70h] BYREF
  _DWORD v17[5]; // [xsp+4h] [xbp-6Ch] BYREF

  rand_len = get_rand_len(a2, a3, a5, a6);
  v11 = rand_len + 1;
  v16 = v11 + a2;
  v12 = (unsigned int)(v11 + a2 + 8);
  memcpy((char *)a4 + v11 + 4, a1, a2);
  *a4 = rand_len + 1 + a2 + 8;
  v13 = *(int *)(a5 + 52);
  v14 = (char *)malloc((unsigned __int8)(v13 + 4));
  memcpy(v14, *(const void **)(a5 + 40), v13);
  *(_DWORD *)&v14[(unsigned __int8)(v13 + 4) - 4] = *(_DWORD *)(a5 + 28);
  arc4random_buf((char *)&v17[-1] - ((v11 + 15) & 0x1FFFFFFF0LL), v11);
  memcpy(a4 + 2, (char *)&v17[-1] - ((v11 + 15) & 0x1FFFFFFF0LL), v11);
  (*(void (__fastcall **)(_DWORD *, _WORD *, __int64, char *, _QWORD))(a5 + 56))(
    v17,
    a4,
    2,
    v14,
    (unsigned __int8)(v13 + 4));
  a4[1] = v17[0];
  if ( rand_len >= 0x7F )
  {
    *(_WORD *)((char *)a4 + 5) = rand_len + 1;
    LOBYTE(v11) = -1;
  }
  *((_BYTE *)a4 + 4) = v11;
  ++*(_DWORD *)(a5 + 28);
  (*(void (__fastcall **)(_DWORD *, _WORD *, _QWORD, char *, _QWORD))(a5 + 56))(
    v17,
    a4,
    (unsigned int)(v16 + 4),
    v14,
    (unsigned __int8)(v13 + 4));
  *(_DWORD *)((char *)a4 + (int)v12 - 4) = v17[0];
  free(v14);
  return v12;
}
