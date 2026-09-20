// _ngtcp2_dcid_apply_validated_path @ 0x100472b6c
__int64 __fastcall ngtcp2_dcid_apply_validated_path(__int64 result, __int64 a2)
{
  *(_BYTE *)(result + 176) |= 1u;
  *(_QWORD *)(result + 168) = *(_QWORD *)(a2 + 96);
  return result;
}
