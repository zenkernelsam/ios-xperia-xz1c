// _ngtcp2_cid_eq @ 0x100472810
bool __fastcall ngtcp2_cid_eq(size_t *a1, _QWORD *a2)
{
  return *a1 == *a2 && memcmp(a1 + 1, a2 + 1, *a1) == 0;
}
