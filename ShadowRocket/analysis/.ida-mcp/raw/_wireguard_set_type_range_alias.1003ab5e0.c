// _wireguard_set_type_range_alias @ 0x1003ab5e0
__n128 __fastcall wireguard_set_type_range_alias(__int64 a1, __int64 a2)
{
  __n128 result; // q0

  *(_BYTE *)(a1 + 176) = 1;
  result = *(__n128 *)a2;
  *(_OWORD *)(a1 + 196) = *(_OWORD *)(a2 + 16);
  *(__n128 *)(a1 + 180) = result;
  return result;
}
