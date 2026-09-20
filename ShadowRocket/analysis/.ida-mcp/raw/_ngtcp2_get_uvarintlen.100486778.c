// _ngtcp2_get_uvarintlen @ 0x100486778
__int64 __fastcall ngtcp2_get_uvarintlen(_BYTE *a1)
{
  return 1LL << (*a1 >> 6);
}
