// _auth_chain_a_pack_data @ 0x10049f198
__int64 __fastcall auth_chain_a_pack_data(__int64 a1, int a2, char *a3, __int64 a4, __int64 a5)
{
  unsigned int rand_len; // w0
  size_t v10; // x22
  char *v11; // x24
  unsigned __int64 v12; // x9
  unsigned __int64 v13; // x8
  unsigned __int64 v14; // x8
  unsigned int v15; // w27
  char *v16; // x0
  char *v17; // x1
  size_t v18; // x2
  int v19; // w24
  size_t v20; // x2
  unsigned __int8 v21; // w25
  int v22; // w22
  char *v23; // x23
  __int64 v25; // [xsp+0h] [xbp-60h] BYREF

  rand_len = auth_chain_get_rand_len(a4, a5, a2, 0);
  *(_WORD *)a3 = *(_WORD *)(a4 + 70) ^ a2;
  v10 = rand_len;
  v11 = (char *)&v25 - ((rand_len + 15LL) & 0x1FFFFFFF0LL);
  arc4random_buf(v11, (int)rand_len);
  if ( a2 < 1 )
  {
    v16 = a3 + 2;
    v17 = v11;
    v18 = v10;
  }
  else
  {
    if ( (int)v10 < 1 )
    {
      v15 = 0;
    }
    else
    {
      v12 = *(_QWORD *)(a4 + 96);
      v13 = *(_QWORD *)(a4 + 88) ^ (*(_QWORD *)(a4 + 88) << 23);
      v14 = (v12 >> 26) ^ (v13 >> 17) ^ v12 ^ v13;
      *(_QWORD *)(a4 + 88) = v12;
      *(_QWORD *)(a4 + 96) = v14;
      v15 = (v14 + v12) % 0x200000011LL % v10;
    }
    aca_crypto_encrypt(a4 + 128, *(__int64 **)(a4 + 208), a1, (unsigned int)a2, &a3[v15 + 2], &v25);
    memcpy(a3 + 2, v11, v15);
    v16 = &a3[v15 + 2 + a2];
    v17 = &v11[v15];
    v18 = (unsigned int)v10 - v15;
  }
  memcpy(v16, v17, v18);
  v19 = v10 + a2;
  v20 = *(int *)(a4 + 52);
  v21 = v20 + 4;
  v22 = (unsigned __int8)(v20 + 4);
  v23 = (char *)&v25 - (((_WORD)v22 + 15) & 0x1F0);
  memcpy(v23, *(const void **)(a4 + 40), v20);
  memintcopy_lt(&v23[v21 - 4], *(_DWORD *)(a4 + 28));
  ++*(_DWORD *)(a4 + 28);
  ss_md5_hmac_with_key(a4 + 56, (__int64)a3, v19 + 2, (__int64)v23, v22);
  *(_WORD *)&a3[v19 + 2] = *(_WORD *)(a4 + 56);
  return (unsigned int)(v19 + 4);
}
