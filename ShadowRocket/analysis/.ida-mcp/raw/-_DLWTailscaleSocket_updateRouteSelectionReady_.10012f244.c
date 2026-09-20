// -[DLWTailscaleSocket updateRouteSelectionReady] @ 0x10012f244
void __cdecl -[DLWTailscaleSocket updateRouteSelectionReady](DLWTailscaleSocket *self, SEL a2)
{
  unsigned __int8 v2; // w9
  bool v3; // w9

  v2 = atomic_load((unsigned __int8 *)&self->_lwipRoutingReady);
  v3 = (v2 & 1) != 0 || self->_onDemandRouteSnapshotActive;
  atomic_store(v3, (unsigned __int8 *)&self->_routeSelectionReady);
}
