// _VLESS_ENC_CTX_up_ref @ 0x1004c9408
unsigned int *__fastcall VLESS_ENC_CTX_up_ref(unsigned int *result)
{
  unsigned int v1; // w8

  if ( result )
  {
    do
      v1 = __ldxr(result);
    while ( __stxr(v1 + 1, result) );
    return (unsigned int *)1;
  }
  return result;
}
