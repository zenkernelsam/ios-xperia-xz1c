// -[DLWTailscaleSocket clearSubnetRouteSnapshots] @ 0x10012dfa8
void __cdecl -[DLWTailscaleSocket clearSubnetRouteSnapshots](DLWTailscaleSocket *self, SEL a2)
{
  unsigned __int64 *p_subnetRouteSnapshot; // x8
  unsigned __int64 v4; // x2

  p_subnetRouteSnapshot = (unsigned __int64 *)&self->_subnetRouteSnapshot;
  do
    v4 = __ldaxr(p_subnetRouteSnapshot);
  while ( __stlxr(0, p_subnetRouteSnapshot) );
  -[DLWTailscaleSocket retireSubnetRouteSnapshot:](self, "retireSubnetRouteSnapshot:", v4);
  -[DLWTailscaleSocket reclaimRetiredSubnetRouteSnapshots](self, "reclaimRetiredSubnetRouteSnapshots");
}
