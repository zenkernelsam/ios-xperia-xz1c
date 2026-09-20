// _ngtcp2_dcid_set_path @ 0x100472974
__int64 __fastcall ngtcp2_dcid_set_path(__int64 a1)
{
  return ngtcp2_path_copy(a1 + 40);
}
