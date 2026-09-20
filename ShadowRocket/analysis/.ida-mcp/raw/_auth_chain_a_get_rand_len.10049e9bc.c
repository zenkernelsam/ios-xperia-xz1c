// _auth_chain_a_get_rand_len @ 0x10049e9bc
__int64 __fastcall auth_chain_a_get_rand_len(__int64 a1, __int64 a2, int a3, unsigned __int64 *a4, __int64 a5)
{
  unsigned __int64 v8; // x9
  unsigned __int64 v9; // x8
  unsigned __int64 v10; // x8
  int v11; // w9
  unsigned __int64 v12; // x9
  unsigned __int64 v13; // x8
  unsigned __int64 v14; // x9
  unsigned __int64 v15; // x8
  unsigned __int64 v16; // x8
  unsigned __int64 v17; // x9
  int v18; // w10

  if ( a3 > 1440 )
    return 0;
  shift128plus_init_from_bin_datalen(a4, a5, 16, a3);
  if ( a3 >= 1301 )
  {
    v8 = a4[1];
    v9 = (v8 >> 26) ^ ((*a4 ^ (*a4 << 23)) >> 17) ^ v8 ^ *a4 ^ (*a4 << 23);
    *a4 = v8;
    a4[1] = v9;
    v10 = v9 + v8;
    v11 = -31 * (v10 / 0x1F);
    return (unsigned int)(v10 + v11);
  }
  if ( a3 >= 901 )
  {
    v12 = a4[1];
    v13 = (v12 >> 26) ^ ((*a4 ^ (*a4 << 23)) >> 17) ^ v12 ^ *a4 ^ (*a4 << 23);
    *a4 = v12;
    a4[1] = v13;
    v10 = v13 + v12;
    v11 = -127 * (v10 / 0x7F);
    return (unsigned int)(v10 + v11);
  }
  v14 = a4[1];
  v15 = (v14 >> 26) ^ ((*a4 ^ (*a4 << 23)) >> 17) ^ v14 ^ *a4 ^ (*a4 << 23);
  *a4 = v14;
  a4[1] = v15;
  v16 = v15 + v14;
  if ( a3 < 401 )
  {
    v17 = v16 / 0x3FD;
    v18 = 1021;
  }
  else
  {
    v17 = v16 / 0x209;
    v18 = 521;
  }
  return (unsigned int)(v16 - v17 * v18);
}
