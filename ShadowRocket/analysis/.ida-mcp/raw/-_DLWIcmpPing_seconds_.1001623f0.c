// -[DLWIcmpPing seconds] @ 0x1001623f0
double __cdecl -[DLWIcmpPing seconds](DLWIcmpPing *self, SEL a2)
{
  double v3; // d0
  double v4; // d8
  double v5; // d0

  -[DLWIcmpPing finishedTime](self, "finishedTime");
  v4 = v3;
  -[DLWIcmpPing startedTime](self, "startedTime");
  return v4 - v5;
}
