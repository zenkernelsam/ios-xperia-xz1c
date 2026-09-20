// -[DLWMuxSessionGroup .cxx_destruct] @ 0x10000be28 size=0x44
void __cdecl -[DLWMuxSessionGroup .cxx_destruct](DLWMuxSessionGroup *self, SEL a2)
{
  objc_storeStrong((id *)&self->_idleCleanupTimer, 0);
  objc_storeStrong((id *)&self->_map, 0);
  objc_storeStrong((id *)&self->_session, 0);
  objc_destroyWeak((id *)&self->_manager);
}