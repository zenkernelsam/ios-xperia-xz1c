// _tailscale_client_clear_exit_node @ 0x1003a7944
bool __fastcall tailscale_client_clear_exit_node(_BOOL8 result)
{
  if ( result )
    return control_clear_exit_node(*(_QWORD *)(result + 8));
  return result;
}
