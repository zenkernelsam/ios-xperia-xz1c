// _nghttp3_range_eq @ 0x10046c174
bool __fastcall nghttp3_range_eq(_QWORD *a1, _QWORD *a2)
{
  return *a1 == *a2 && a1[1] == a2[1];
}
