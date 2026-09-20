// -[DLWHTTP2UpstreamConnection .cxx_destruct] @ 0x1000fccb8
void __cdecl -[DLWHTTP2UpstreamConnection .cxx_destruct](DLWHTTP2UpstreamConnection *self, SEL a2)
{
  objc_storeStrong((id *)&self->_h1Simulator, 0);
  objc_storeStrong((id *)&self->_codec, 0);
  objc_destroyWeak((id *)&self->_delegate);
}
