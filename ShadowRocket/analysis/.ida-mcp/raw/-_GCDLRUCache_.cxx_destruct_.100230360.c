// -[GCDLRUCache .cxx_destruct] @ 0x100230360
void __cdecl -[GCDLRUCache .cxx_destruct](GCDLRUCache *self, SEL a2)
{
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong((id *)&self->_lru, 0);
}
