// -[DLWNetworkUsage .cxx_destruct] @ 0x1000ccaa0
void __cdecl -[DLWNetworkUsage .cxx_destruct](DLWNetworkUsage *self, SEL a2)
{
  objc_storeStrong((id *)&self->flushTimer, 0);
  objc_storeStrong((id *)&self->queue, 0);
  objc_storeStrong((id *)&self->stats, 0);
}
