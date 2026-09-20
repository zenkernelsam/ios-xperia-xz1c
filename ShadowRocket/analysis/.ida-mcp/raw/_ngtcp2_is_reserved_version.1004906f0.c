// _ngtcp2_is_reserved_version @ 0x1004906f0
bool __fastcall ngtcp2_is_reserved_version(int a1)
{
  return (~a1 & 0xA0A0A0A) == 0;
}
