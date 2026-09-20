// -[DLWHTTP2ProxyCoordinator setDelegate:] @ 0x1000f8b80
void __cdecl -[DLWHTTP2ProxyCoordinator setDelegate:](DLWHTTP2ProxyCoordinator *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_delegate, a3);
}
