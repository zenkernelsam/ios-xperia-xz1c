// _ngtcp2_put_uint16 @ 0x1004865a8
__int64 __fastcall ngtcp2_put_uint16(__int64 a1, __int16 a2)
{
  __int16 v3; // [xsp+Eh] [xbp-2h] BYREF

  v3 = a2;
  return ngtcp2_cpymem(a1, &v3, 2);
}
