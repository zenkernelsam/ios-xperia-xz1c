// _control_get_exit_node_peer @ 0x100395988
_BYTE *__fastcall control_get_exit_node_peer(_BYTE *result)
{
  _BYTE *v1; // x19
  __int64 v2; // x8

  if ( result )
  {
    v1 = result;
    if ( result[128040] != 1 )
      return 0;
    if ( result[128043] )
    {
      result = (_BYTE *)control_find_peer_by_stable_id((__int64)result, result + 128043);
      if ( result )
        return result;
    }
    v2 = *((unsigned int *)v1 + 16066);
    if ( (int)v2 < 1 )
      return 0;
    for ( result = v1 + 1800; result[970] != 1; result += 976 )
    {
      if ( !--v2 )
        return 0;
    }
  }
  return result;
}
