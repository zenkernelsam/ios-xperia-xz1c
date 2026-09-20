// _ngtcp2_crypto_hkdf_extract @ 0x10046e588
__int64 __fastcall ngtcp2_crypto_hkdf_extract(__int64 a1, _QWORD *a2, __int64 a3, __int64 a4, __int64 a5, __int64 a6)
{
  __int64 v11; // x24
  __int64 v13; // [xsp+8h] [xbp-38h] BYREF

  v11 = *a2;
  v13 = sub_100267EA0(*a2);
  if ( (unsigned int)sub_1002710E8(a1, &v13, v11, a3, a4, a5, a6) == 1 )
    return 0;
  else
    return 0xFFFFFFFFLL;
}
