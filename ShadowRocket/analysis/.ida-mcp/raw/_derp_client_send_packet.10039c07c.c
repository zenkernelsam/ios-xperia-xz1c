// _derp_client_send_packet @ 0x10039c07c
__int64 __fastcall derp_client_send_packet(_DWORD *a1, __int128 *a2, void *__src, size_t __n, __int64 a5, size_t a6)
{
  if ( *a1 == 4 )
    return derp_build_send_packet(a5, a6, a2, __src, __n);
  else
    return 0;
}
