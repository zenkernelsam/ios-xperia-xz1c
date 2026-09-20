// _OpenSSLSetCertificates @ 0x100231688
__int64 __fastcall OpenSSLSetCertificates(__int64 *a1, void *a2)
{
  return SSL_set_certificates(*a1, a2);
}
