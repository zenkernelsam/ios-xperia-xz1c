// _tailscale_client_get_exit_node_peer @ 0x1003a6ecc
_BYTE *__fastcall tailscale_client_get_exit_node_peer(_BYTE *result)
{
  if ( result )
    return control_get_exit_node_peer(*((_BYTE **)result + 1));
  return result;
}
