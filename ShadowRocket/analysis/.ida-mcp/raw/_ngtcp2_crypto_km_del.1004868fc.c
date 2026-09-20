// _ngtcp2_crypto_km_del @ 0x1004868fc
_QWORD *__fastcall ngtcp2_crypto_km_del(_QWORD *result, __int64 a2)
{
  _QWORD *v3; // x19
  rsize_t v4; // x1

  if ( result )
  {
    v3 = result;
    v4 = result[1];
    if ( v4 )
      ngtcp2_secure_clear(*result, v4);
    return (_QWORD *)ngtcp2_mem_free(a2, v3);
  }
  return result;
}
