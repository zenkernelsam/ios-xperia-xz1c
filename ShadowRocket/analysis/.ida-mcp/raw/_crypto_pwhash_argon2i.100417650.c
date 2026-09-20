// _crypto_pwhash_argon2i @ 0x100417650
__int64 __fastcall crypto_pwhash_argon2i(
        void *a1,
        size_t a2,
        void *a3,
        __int64 a4,
        __int64 a5,
        unsigned __int64 a6,
        unsigned __int64 a7,
        int a8)
{
  int *v16; // x0
  int v17; // w8

  bzero(a1, a2);
  if ( HIDWORD(a2) )
    goto LABEL_2;
  if ( a2 <= 0xF )
    goto LABEL_4;
  if ( (a6 | a4) >> 32 || a7 >= 0x3FFFFFFFC01LL )
  {
LABEL_2:
    v16 = __error();
    v17 = 27;
LABEL_5:
    *v16 = v17;
    return 0xFFFFFFFFLL;
  }
  if ( a6 < 3 || !(a7 >> 13) || a1 == a3 || a8 != 1 )
  {
LABEL_4:
    v16 = __error();
    v17 = 22;
    goto LABEL_5;
  }
  if ( (unsigned int)argon2i_hash_raw(a6, a7 >> 10, 1, a3, a4, a5, 16, a1) )
    return 0xFFFFFFFFLL;
  else
    return 0;
}
