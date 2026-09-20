// _masque_session_free @ 0x1004474d0 size=0x9c
void __fastcall masque_session_free(void **a1)
{
  if ( a1 )
  {
    if ( *(_DWORD *)a1 )
    {
      if ( *(_DWORD *)a1 == 1 )
        masque_h2_free(a1);
    }
    else
    {
      masque_h3_free(a1);
      masque_quic_free(a1);
    }
    masque_tls_free(a1);
    free(a1[121]);
    free(a1[123]);
    free(a1[125]);
    free(a1[19]);
    free(a1[20]);
    free(a1[21]);
    free(a1[22]);
    free(a1[24]);
    free(a1);
  }
}