// -[DLWHTTP2UpstreamConnection setNeedsConnectionPreface:] @ 0x1000fcca8
void __cdecl -[DLWHTTP2UpstreamConnection setNeedsConnectionPreface:](
        DLWHTTP2UpstreamConnection *self,
        SEL a2,
        bool a3)
{
  self->_needsConnectionPreface = a3;
}
