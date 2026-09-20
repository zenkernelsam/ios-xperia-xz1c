// -[DLWGroupTester .cxx_destruct] @ 0x100168614
void __cdecl -[DLWGroupTester .cxx_destruct](DLWGroupTester *self, SEL a2)
{
  objc_storeStrong((id *)&self->_closingSelfRetain, 0);
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong((id *)&self->_cache, 0);
  objc_destroyWeak((id *)&self->_group);
  objc_destroyWeak((id *)&self->_policyGroup);
  objc_storeStrong((id *)&self->_fallbackTestContext, 0);
  objc_storeStrong((id *)&self->_times, 0);
  objc_storeStrong((id *)&self->_items, 0);
  objc_storeStrong((id *)&self->_servers, 0);
  objc_storeStrong((id *)&self->_waitCloseStreams, 0);
  objc_storeStrong((id *)&self->_streams, 0);
  objc_storeStrong((id *)&self->_lastServerId, 0);
  objc_storeStrong((id *)&self->_lastPolicy, 0);
}
