// _ngtcp2_stateless_reset_token_eq @ 0x100490cb8
bool __fastcall ngtcp2_stateless_reset_token_eq(_QWORD *a1, _QWORD *a2)
{
  return *a1 == *a2 && a1[1] == a2[1];
}
