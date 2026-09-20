// _tailscale_client_select_exit_node @ 0x1003a7934
__int64 __fastcall tailscale_client_select_exit_node(__int64 result, char *a2, char a3)
{
  if ( result )
    return control_select_exit_node(*(_QWORD *)(result + 8), a2, a3);
  return result;
}
