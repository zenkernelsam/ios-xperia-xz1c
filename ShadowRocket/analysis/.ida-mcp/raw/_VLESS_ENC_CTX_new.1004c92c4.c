// _VLESS_ENC_CTX_new @ 0x1004c92c4
pthread_mutex_t *__fastcall VLESS_ENC_CTX_new(char *a1)
{
  pthread_mutex_t *v2; // x0
  pthread_mutex_t *v3; // x19
  int v4; // w0

  v2 = (pthread_mutex_t *)calloc(1u, 0x1A0u);
  v3 = v2;
  if ( v2 )
  {
    LODWORD(v2->__sig) = 1;
    if ( pthread_mutex_init(v2 + 4, 0) )
    {
      free(v3);
      return 0;
    }
    v4 = vless_enc_parse_key(a1, (__int64)v3);
    if ( v4 < 0 || v4 == 1 )
    {
      VLESS_ENC_CTX_free(v3);
      return 0;
    }
  }
  return v3;
}
