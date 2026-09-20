// -[DLWHTTP2UpstreamConnection createStreamId] @ 0x1000fc2a8
int __cdecl -[DLWHTTP2UpstreamConnection createStreamId](DLWHTTP2UpstreamConnection *self, SEL a2)
{
  DLWHTTP2H1Simulator *v3; // x19
  int v4; // w20

  if ( (void *)-[DLWHTTP2UpstreamConnection protocolType](self, "protocolType") == (void *)2 )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamConnection h1Simulator](self, "h1Simulator"));
    v4 = -[DLWHTTP2H1Simulator createStreamId](v3, "createStreamId");
    objc_release(v3);
  }
  else
  {
    v4 = -[DLWHTTP2UpstreamConnection nextStreamId](self, "nextStreamId");
    -[DLWHTTP2UpstreamConnection setNextStreamId:](
      self,
      "setNextStreamId:",
      (unsigned int)-[DLWHTTP2UpstreamConnection nextStreamId](self, "nextStreamId") + 2);
  }
  return v4;
}
