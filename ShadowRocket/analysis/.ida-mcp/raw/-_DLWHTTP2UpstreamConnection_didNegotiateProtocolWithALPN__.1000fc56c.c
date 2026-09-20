// -[DLWHTTP2UpstreamConnection didNegotiateProtocolWithALPN:] @ 0x1000fc56c
void __cdecl -[DLWHTTP2UpstreamConnection didNegotiateProtocolWithALPN:](
        DLWHTTP2UpstreamConnection *self,
        SEL a2,
        id a3)
{
  id v4; // x20

  v4 = objc_retain(a3);
  -[DLWHTTP2UpstreamConnection setState:](self, "setState:", 2);
  -[DLWHTTP2UpstreamConnection handleNegotiatedProtocolWithALPN:](self, "handleNegotiatedProtocolWithALPN:", v4);
  objc_release(v4);
}
