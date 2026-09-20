// _wa_sudoku_write_kip_message @ 0x1004bfcf4
__int64 __fastcall wa_sudoku_write_kip_message(
        __int64 a1,
        char a2,
        __int64 a3,
        size_t a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int64 a10,
        void *a11,
        const void *a12)
{
  __int64 v12; // x22
  __int64 v17; // [xsp+8h] [xbp-38h] BYREF
  void *v18; // [xsp+10h] [xbp-30h] BYREF
  void *__src; // [xsp+18h] [xbp-28h] BYREF

  v12 = 0;
  v18 = 0;
  if ( a1 && !(a4 >> 16) )
  {
    if ( a3 || !a4 )
    {
      if ( (unsigned int)sub_1004BA52C(a3, a4, a1, &__src, &v18)
        && (unsigned int)sudoku_buf_replace_space(a1, a4 + 6, &v17) )
      {
        *(_BYTE *)v17 = 107;
        *(_BYTE *)(v17 + 1) = 105;
        *(_BYTE *)(v17 + 2) = 112;
        *(_BYTE *)(v17 + 3) = a2;
        *(_WORD *)(v17 + 4) = bswap32(a4) >> 16;
        if ( a4 )
          memcpy((void *)(v17 + 6), __src, a4);
        v12 = 1;
      }
      else
      {
        v12 = 0;
      }
      free(v18);
    }
    else
    {
      return 0;
    }
  }
  return v12;
}
