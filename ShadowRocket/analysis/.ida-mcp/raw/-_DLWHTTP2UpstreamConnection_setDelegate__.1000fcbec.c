// -[DLWHTTP2UpstreamConnection setDelegate:] @ 0x1000fcbec
void __cdecl -[DLWHTTP2UpstreamConnection setDelegate:](DLWHTTP2UpstreamConnection *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_delegate, a3);
}
