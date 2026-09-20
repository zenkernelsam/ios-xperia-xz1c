// -[DLWNetworkUsage clearPendingCounters] @ 0x1000cc620
void __cdecl -[DLWNetworkUsage clearPendingCounters](DLWNetworkUsage *self, SEL a2)
{
  self->pendingRejectReqs = 0;
  self->pendingDirectReqs = 0;
  self->pendingProxyReqs = 0;
  self->pendingDirectInBytes = 0;
  self->pendingDirectOutBytes = 0;
  self->pendingProxyInBytes = 0;
  self->pendingProxyOutBytes = 0;
  self->pendingWifiInBytes = 0;
  self->pendingWifiOutBytes = 0;
  self->pendingCellularInBytes = 0;
  self->pendingCellularOutBytes = 0;
}
