// _control_get_selected_exit_node_id @ 0x100395abc
__int64 __fastcall control_get_selected_exit_node_id(__int64 result)
{
  if ( result )
  {
    if ( *(_BYTE *)(result + 128043) )
      result += 128043;
    else
      return 0;
  }
  return result;
}
