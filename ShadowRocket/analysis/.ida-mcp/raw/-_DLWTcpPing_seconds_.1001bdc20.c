// -[DLWTcpPing seconds] @ 0x1001bdc20
double __cdecl -[DLWTcpPing seconds](DLWTcpPing *self, SEL a2)
{
  double v3; // d0
  double v4; // d8
  double v5; // d0

  -[DLWTcpPing finishedTime](self, "finishedTime");
  v4 = v3;
  -[DLWTcpPing startedTime](self, "startedTime");
  return v4 - v5;
}
