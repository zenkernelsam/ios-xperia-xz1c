// _tunnel_set_type_range_alias @ 0x1003ab9d0 size=0xc
__int64 __fastcall tunnel_set_type_range_alias(__int64 result)
{
  if ( result )
    return wireguard_set_type_range_alias();
  return result;
}