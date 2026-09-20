// sub_1001D2980 @ 0x1001d2980
size_t __fastcall sub_1001D2980(__int64 a1, unsigned __int8 *a2)
{
  int v4; // w8
  __int64 v5; // x0
  unsigned __int8 *v6; // x1
  size_t v7; // x2

  v4 = a2[17];
  if ( v4 == 4 )
  {
    sub_1000C15A0(a1, "\x03", 1u);
    v5 = a1;
    v6 = a2;
    v7 = 16;
  }
  else if ( v4 == 1 )
  {
    sub_1000C15A0(a1, "\x01", 1u);
    v5 = a1;
    v6 = a2;
    v7 = 4;
  }
  else
  {
    sub_1000C15A0(a1, "\x02", 1u);
    sub_1000C15A0(a1, a2 + 16, 1u);
    v6 = (unsigned __int8 *)sub_1000C1B94(a2);
    v7 = a2[16];
    v5 = a1;
  }
  sub_1000C15A0(v5, v6, v7);
  return sub_1000C15A0(a1, a2 + 20, 2u);
}
