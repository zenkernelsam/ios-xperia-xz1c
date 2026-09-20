// _control_has_subnet_route_for_destination @ 0x100395940
__int64 __fastcall control_has_subnet_route_for_destination(__int64 result, __int64 a2, __int64 a3)
{
  if ( result )
    return *(_BYTE *)(result + 128040) == 1 && *(_BYTE *)(result + 127961) == 1 && sub_10039575C(result, a2, a3, 1) != 0;
  return result;
}
