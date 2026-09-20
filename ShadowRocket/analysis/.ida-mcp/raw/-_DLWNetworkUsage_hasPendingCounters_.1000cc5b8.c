// -[DLWNetworkUsage hasPendingCounters] @ 0x1000cc5b8
bool __cdecl -[DLWNetworkUsage hasPendingCounters](DLWNetworkUsage *self, SEL a2)
{
  return self->pendingRejectReqs
      || self->pendingDirectReqs
      || self->pendingProxyReqs
      || self->pendingDirectInBytes
      || self->pendingDirectOutBytes
      || self->pendingProxyInBytes
      || self->pendingProxyOutBytes
      || self->pendingWifiInBytes
      || self->pendingWifiOutBytes
      || self->pendingCellularInBytes
      || self->pendingCellularOutBytes != 0;
}
