// -[DLWXHTTP3Socket setParentSocket:] @ 0x1001c9414
void __cdecl -[DLWXHTTP3Socket setParentSocket:](DLWXHTTP3Socket *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_parentSocket, a3);
}
