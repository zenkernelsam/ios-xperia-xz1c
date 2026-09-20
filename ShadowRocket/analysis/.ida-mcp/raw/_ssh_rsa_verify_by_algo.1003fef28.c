// _ssh_rsa_verify_by_algo @ 0x1003fef28
__int64 ssh_rsa_verify_by_algo(
        _QWORD *a1,
        const char *a2,
        __int64 a3,
        unsigned int a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        ...)
{
  __int64 result; // x0
  __int64 v14; // x0
  __int64 v15; // x2
  _BYTE v16[64]; // [xsp+8h] [xbp-78h] BYREF

  if ( !a1 )
    return 0xFFFFFFFFLL;
  result = 0xFFFFFFFFLL;
  if ( a5 && a3 && *a1 && a2 )
  {
    if ( !strcmp(a2, "rsa-sha2-512") )
    {
      if ( (unsigned int)ssh_sha512(a5, a6, (__int64)v16) )
        return 0xFFFFFFFFLL;
      v14 = 674;
      v15 = 64;
    }
    else
    {
      if ( strcmp(a2, "ssh-rsa") )
      {
        if ( !strcmp(a2, "rsa-sha2-256") && !(unsigned int)ssh_sha256(a5, a6, (__int64)v16) )
        {
          v14 = 672;
          v15 = 32;
          goto LABEL_17;
        }
        return 0xFFFFFFFFLL;
      }
      if ( (unsigned int)ssh_sha1(a5, a6, (__int64)v16) )
        return 0xFFFFFFFFLL;
      v14 = 64;
      v15 = 20;
    }
LABEL_17:
    if ( (unsigned int)sub_1002772F8(v14, v16, v15, a3, a4, *a1) == 1 )
      return 0;
    else
      return 0xFFFFFFFFLL;
  }
  return result;
}
