// -[DLWNetworkUsageMonitor .cxx_destruct] @ 0x1000cdc38
void __cdecl -[DLWNetworkUsageMonitor .cxx_destruct](DLWNetworkUsageMonitor *self, SEL a2)
{
  objc_storeStrong(&self->_block, 0);
  objc_storeStrong((id *)&self->timer, 0);
  objc_storeStrong((id *)&self->controlChannel, 0);
  objc_storeStrong((id *)&self->queue, 0);
  objc_storeStrong((id *)&self->stats, 0);
}
