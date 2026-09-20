// -[DLWHTTP2RuleMatcher matchTime] @ 0x1000a7db4
double __cdecl -[DLWHTTP2RuleMatcher matchTime](DLWHTTP2RuleMatcher *self, SEL a2)
{
  double Current; // d8
  double v4; // d0

  Current = CFAbsoluteTimeGetCurrent();
  -[DLWHTTP2RuleMatcher startTime](self, "startTime");
  return Current - v4;
}
