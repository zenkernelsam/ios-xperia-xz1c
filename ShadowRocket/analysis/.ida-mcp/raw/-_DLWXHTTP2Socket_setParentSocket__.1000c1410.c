// -[DLWXHTTP2Socket setParentSocket:] @ 0x1000c1410
void __cdecl -[DLWXHTTP2Socket setParentSocket:](DLWXHTTP2Socket *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_parentSocket, a3);
}
