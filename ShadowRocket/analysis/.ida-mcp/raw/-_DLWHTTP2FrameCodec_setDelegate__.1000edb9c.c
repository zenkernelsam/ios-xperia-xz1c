// -[DLWHTTP2FrameCodec setDelegate:] @ 0x1000edb9c
void __cdecl -[DLWHTTP2FrameCodec setDelegate:](DLWHTTP2FrameCodec *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_delegate, a3);
}
