// _tailscale_client_get_exit_node_allow_lan_access @ 0x1003a7964
__int64 __fastcall tailscale_client_get_exit_node_allow_lan_access(__int64 result)
{
  if ( result )
    return control_get_exit_node_allow_lan_access(*(_QWORD *)(result + 8));
  return result;
}
