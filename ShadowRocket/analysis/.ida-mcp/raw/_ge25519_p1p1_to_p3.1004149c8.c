// _ge25519_p1p1_to_p3 @ 0x1004149c8
__int64 __fastcall ge25519_p1p1_to_p3(__int64 a1, __int64 a2)
{
  sub_100413E38(a1, a2, a2 + 120);
  sub_100413E38(a1 + 40, a2 + 40, a2 + 80);
  sub_100413E38(a1 + 80, a2 + 80, a2 + 120);
  return sub_100413E38(a1 + 120, a2, a2 + 40);
}
