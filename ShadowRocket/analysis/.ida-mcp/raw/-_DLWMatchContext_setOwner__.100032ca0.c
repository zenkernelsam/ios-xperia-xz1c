// -[DLWMatchContext setOwner:] @ 0x100032ca0
void __cdecl -[DLWMatchContext setOwner:](DLWMatchContext *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_owner, a3);
}
