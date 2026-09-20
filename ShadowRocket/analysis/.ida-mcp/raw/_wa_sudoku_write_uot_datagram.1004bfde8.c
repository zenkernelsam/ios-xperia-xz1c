// _wa_sudoku_write_uot_datagram @ 0x1004bfde8
__int64 __fastcall wa_sudoku_write_uot_datagram(
        __int64 a1,
        __int64 a2,
        size_t a3,
        __int64 a4,
        size_t a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        _WORD *a10,
        void *a11,
        void *a12,
        const void *a13,
        const void *a14)
{
  __int64 v14; // x22
  _WORD *v20; // [xsp+8h] [xbp-58h] BYREF
  void *v21; // [xsp+10h] [xbp-50h] BYREF
  void *v22; // [xsp+18h] [xbp-48h] BYREF
  void *v23; // [xsp+20h] [xbp-40h] BYREF
  void *__src; // [xsp+28h] [xbp-38h] BYREF

  v14 = 0;
  v21 = 0;
  v22 = 0;
  if ( a1 && a2 && a3 - 0x10000 >= 0xFFFFFFFFFFFF0001LL && !(a5 >> 16) )
  {
    if ( a4 || !a5 )
    {
      if ( (unsigned int)sub_1004BA52C(a2, a3, a1, &__src, &v22)
        && (unsigned int)sub_1004BA52C(a4, a5, a1, &v23, &v21)
        && (unsigned int)sudoku_buf_replace_space(a1, a3 + a5 + 4, &v20) )
      {
        *v20 = bswap32(a3) >> 16;
        v20[1] = bswap32(a5) >> 16;
        memcpy(v20 + 2, __src, a3);
        if ( a5 )
          memcpy((char *)v20 + a3 + 4, v23, a5);
        v14 = 1;
      }
      else
      {
        v14 = 0;
      }
      free(v21);
      free(v22);
    }
    else
    {
      return 0;
    }
  }
  return v14;
}
