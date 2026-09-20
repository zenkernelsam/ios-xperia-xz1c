// _ngtcp2_crypto_version_negotiation_cb @ 0x10049b0e4
__int64 __fastcall ngtcp2_crypto_version_negotiation_cb(__int64 a1, unsigned int a2, __int64 *a3)
{
  if ( (unsigned int)ngtcp2_crypto_derive_and_install_vneg_initial_key(a1, 0, 0, 0, 0, 0, 0, 0, 0, 0, a2, a3) )
    return 4294966794LL;
  else
    return 0;
}
