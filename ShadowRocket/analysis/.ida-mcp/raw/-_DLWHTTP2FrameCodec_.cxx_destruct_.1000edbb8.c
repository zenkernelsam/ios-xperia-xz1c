// -[DLWHTTP2FrameCodec .cxx_destruct] @ 0x1000edbb8
void __cdecl -[DLWHTTP2FrameCodec .cxx_destruct](DLWHTTP2FrameCodec *self, SEL a2)
{
  objc_destroyWeak((id *)&self->_delegate);
  objc_storeStrong((id *)&self->_pendingDataFrames, 0);
  objc_storeStrong((id *)&self->_pendingHeaders, 0);
}
