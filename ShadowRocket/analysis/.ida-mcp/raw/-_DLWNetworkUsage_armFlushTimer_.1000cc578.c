// -[DLWNetworkUsage armFlushTimer] @ 0x1000cc578
void __cdecl -[DLWNetworkUsage armFlushTimer](DLWNetworkUsage *self, SEL a2)
{
  OS_dispatch_source *flushTimer; // x19
  dispatch_time_t v3; // x1

  flushTimer = self->flushTimer;
  v3 = dispatch_time(0, 1000000000);
  dispatch_source_set_timer((dispatch_source_t)flushTimer, v3, 0xFFFFFFFFFFFFFFFFLL, 0x1DCD6500u);
}
