// -[DLWHTTP2H1Simulator createStreamId] @ 0x1000ee8c0
int __cdecl -[DLWHTTP2H1Simulator createStreamId](DLWHTTP2H1Simulator *self, SEL a2)
{
  int v3; // w20

  v3 = -[DLWHTTP2H1Simulator nextStreamId](self, "nextStreamId");
  -[DLWHTTP2H1Simulator setNextStreamId:](
    self,
    "setNextStreamId:",
    (unsigned int)-[DLWHTTP2H1Simulator nextStreamId](self, "nextStreamId") + 2);
  return v3;
}
