// -[DLWHTTP2H1ConnectionWrapper setDelegate:] @ 0x1000ee5f0
void __cdecl -[DLWHTTP2H1ConnectionWrapper setDelegate:](DLWHTTP2H1ConnectionWrapper *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_delegate, a3);
}
