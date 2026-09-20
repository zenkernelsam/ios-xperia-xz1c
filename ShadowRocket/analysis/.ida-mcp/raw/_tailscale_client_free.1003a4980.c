// _tailscale_client_free @ 0x1003a4980
void __fastcall tailscale_client_free(void **a1)
{
  void *v2; // x0
  void *v3; // x0

  if ( a1 )
  {
    v2 = *a1;
    if ( v2 )
    {
      free(v2);
      *a1 = 0;
    }
    v3 = a1[1];
    if ( v3 )
    {
      free(v3);
      a1[1] = 0;
    }
    tailscale_client_clear_wg_peers((__int64)a1);
    free(a1);
  }
}
