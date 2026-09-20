// _shift128plus_init_from_bin_datalen @ 0x10049da88
__int64 __fastcall shift128plus_init_from_bin_datalen(unsigned __int64 *a1, __int64 a2, int a3, __int16 a4)
{
  int v6; // w8
  __int64 result; // x0
  int8x8_t v8; // d1
  unsigned __int64 v9; // x9
  unsigned __int64 v10; // x10
  int v11; // w8
  unsigned __int64 v12; // x11
  __int128 v13; // [xsp+8h] [xbp-28h] BYREF

  *((_QWORD *)&v13 + 1) = 0;
  *(_QWORD *)((char *)&v13 + 2) = 0;
  if ( a3 >= 16 )
    v6 = 16;
  else
    v6 = a3;
  result = __memcpy_chk(&v13, a2, v6, 16);
  LOWORD(v13) = a4;
  if ( g_endian_test == 1 )
  {
    *(_OWORD *)a1 = v13;
  }
  else
  {
    v8 = vrev64_s8(*(int8x8_t *)((char *)&v13 + 8));
    *a1 = (unsigned __int64)vrev64_s8(*(int8x8_t *)&v13);
    a1[1] = (unsigned __int64)v8;
  }
  v10 = *a1;
  v9 = a1[1];
  v11 = 4;
  do
  {
    v12 = v9;
    v9 = (v12 >> 26) ^ ((v10 ^ (v10 << 23)) >> 17) ^ v12 ^ v10 ^ (v10 << 23);
    v10 = v12;
    --v11;
  }
  while ( v11 );
  *a1 = v12;
  a1[1] = v9;
  return result;
}
