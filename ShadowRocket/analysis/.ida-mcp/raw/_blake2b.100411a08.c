// _blake2b @ 0x100411a08
__int64 __fastcall blake2b(void *a1, char *a2, __int64 a3, __int64 a4, size_t a5, __int64 a6, __int64 a7, __int64 a8)
{
  __int64 v12; // x3
  __int64 v13; // x4
  __int64 v14; // x5
  __int64 v15; // x6
  __int64 v16; // x7
  _OWORD v18[23]; // [xsp+0h] [xbp-1B0h] BYREF

  if ( !a2 && a5 || !a1 || (unsigned __int8)(a4 - 65) <= 0xBFu || !a3 && (_DWORD)a6 || (unsigned int)a6 >= 0x41 )
    sodium_misuse((__int64)a1, (__int64)a2, a3, a4, a5, a6, a7, a8);
  if ( (_DWORD)a6 )
    blake2b_init_key(v18, a4, a3, a6, a5, a6, a7, a8);
  else
    blake2b_init(v18, a4, a3, a4, a5, a6, a7, a8);
  blake2b_update((__int64)v18, a2, a5);
  blake2b_final((__int64)v18, a1, a4, v12, v13, v14, v15, v16);
  return 0;
}
