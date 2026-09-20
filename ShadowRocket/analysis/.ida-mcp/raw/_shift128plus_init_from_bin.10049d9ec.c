// _shift128plus_init_from_bin @ 0x10049d9ec
int8x8_t __fastcall shift128plus_init_from_bin(__int64 a1, __int64 a2, int a3)
{
  int v4; // w8
  int8x8_t result; // d0
  int8x8_t v6; // d1
  __int128 v7; // [xsp+8h] [xbp-28h] BYREF

  v7 = 0u;
  if ( a3 >= 16 )
    v4 = 16;
  else
    v4 = a3;
  __memcpy_chk(&v7, a2, v4, 16);
  if ( g_endian_test == 1 )
  {
    result = (int8x8_t)v7;
    *(_OWORD *)a1 = v7;
  }
  else
  {
    result = vrev64_s8(*(int8x8_t *)&v7);
    v6 = vrev64_s8(*(int8x8_t *)((char *)&v7 + 8));
    *(int8x8_t *)a1 = result;
    *(int8x8_t *)(a1 + 8) = v6;
  }
  return result;
}
