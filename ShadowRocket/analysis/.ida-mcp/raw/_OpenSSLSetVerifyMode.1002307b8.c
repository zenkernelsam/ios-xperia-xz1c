// _OpenSSLSetVerifyMode @ 0x1002307b8
__int64 __fastcall OpenSSLSetVerifyMode(__int64 *a1, int a2)
{
  return SSL_set_verify_enabled(*a1, a2);
}
