// -[DLWTailscaleSocket canRouteUsingLiveOrOnDemandSnapshot] @ 0x10012dad0
bool __cdecl -[DLWTailscaleSocket canRouteUsingLiveOrOnDemandSnapshot](DLWTailscaleSocket *self, SEL a2)
{
  unsigned __int8 v2; // w8

  v2 = atomic_load((unsigned __int8 *)&self->_routeSelectionReady);
  return v2 & 1;
}
