// -[DLWHTTP2FrameCodec delegate] @ 0x1000edb84
DLWHTTP2FrameCodecDelegate *__cdecl -[DLWHTTP2FrameCodec delegate](DLWHTTP2FrameCodec *self, SEL a2)
{
  return (DLWHTTP2FrameCodecDelegate *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_delegate));
}
