// -[DLWHTTP2H1ConnectionWrapper didNegotiateProtocolWithALPN:] @ 0x1000edd9c
void __cdecl -[DLWHTTP2H1ConnectionWrapper didNegotiateProtocolWithALPN:](
        DLWHTTP2H1ConnectionWrapper *self,
        SEL a2,
        id a3)
{
  DLWHTTP2H1ConnectionWrapperDelegate *v4; // x0
  DLWHTTP2H1ConnectionWrapperDelegate *v5; // x20

  -[DLWHTTP2H1ConnectionWrapper setIsConnected:](self, "setIsConnected:", 1);
  -[DLWHTTP2UpstreamBase startReading](self, "startReading");
  v4 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1ConnectionWrapper delegate](self, "delegate"));
  v5 = v4;
  if ( v4 )
    -[DLWHTTP2H1ConnectionWrapperDelegate wrapperDidConnect:](v4, "wrapperDidConnect:", self);
  objc_release(v5);
}
