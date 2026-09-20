// _ge25519_p1p1_to_p2 @ 0x100414984
__int64 __fastcall ge25519_p1p1_to_p2(__int64 a1, __int64 a2)
{
  sub_100413E38(a1, a2, a2 + 120);
  sub_100413E38(a1 + 40, a2 + 40, a2 + 80);
  return sub_100413E38(a1 + 80, a2 + 80, a2 + 120);
}
