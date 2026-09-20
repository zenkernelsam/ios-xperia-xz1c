// _ngtcp2_put_uint32be @ 0x10048657c
__int64 __fastcall ngtcp2_put_uint32be(__int64 a1, unsigned int a2)
{
  unsigned int v3; // [xsp+Ch] [xbp-4h] BYREF

  v3 = bswap32(a2);
  return ngtcp2_cpymem(a1, &v3, 4);
}
