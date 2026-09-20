// -[DLWMessageChannel .cxx_destruct] @ 0x100155fc8
void __cdecl -[DLWMessageChannel .cxx_destruct](DLWMessageChannel *self, SEL a2)
{
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong((id *)&self->_listenerIdentifier, 0);
  objc_storeStrong(&self->_listenerBlock, 0);
}
