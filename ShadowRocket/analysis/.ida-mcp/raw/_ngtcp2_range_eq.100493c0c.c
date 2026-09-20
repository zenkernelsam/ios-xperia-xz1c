// _ngtcp2_range_eq @ 0x100493c0c
bool __fastcall ngtcp2_range_eq(_QWORD *a1, _QWORD *a2)
{
  return *a1 == *a2 && a1[1] == a2[1];
}
