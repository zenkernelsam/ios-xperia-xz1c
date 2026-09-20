// -[DLWLowSocket .cxx_destruct] @ 0x100028758 size=0x90
void __cdecl -[DLWLowSocket .cxx_destruct](DLWLowSocket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_queryScheduler, 0);
  objc_storeStrong((id *)&self->_queries, 0);
  objc_storeStrong((id *)&self->_pendings, 0);
  objc_storeStrong((id *)&self->_uuid, 0);
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong((id *)&self->_nameservers, 0);
  objc_storeStrong((id *)&self->_smap, 0);
  objc_storeStrong((id *)&self->_route, 0);
  objc_storeStrong((id *)&self->_cache, 0);
  objc_storeStrong((id *)&self->_lwipContext, 0);
}