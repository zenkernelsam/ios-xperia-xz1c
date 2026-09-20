// _tailscale_client_get_selected_exit_node_id @ 0x1003a7954
__int64 __fastcall tailscale_client_get_selected_exit_node_id(__int64 result)
{
  if ( result )
    return control_get_selected_exit_node_id(*(_QWORD *)(result + 8));
  return result;
}
