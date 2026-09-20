// -[DLWHTTP2UpstreamConnection delegate] @ 0x1000fcbcc
DLWHTTP2UpstreamConnectionDelegate *__cdecl -[DLWHTTP2UpstreamConnection delegate](
        DLWHTTP2UpstreamConnection *self,
        SEL a2)
{
  return (DLWHTTP2UpstreamConnectionDelegate *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_delegate));
}
