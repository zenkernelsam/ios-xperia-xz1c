// -[DLWTailscaleSocket retireSubnetRouteSnapshot:] @ 0x10012dbd4
void __cdecl -[DLWTailscaleSocket retireSubnetRouteSnapshot:](
        DLWTailscaleSocket *self,
        SEL a2,
        $9DD22B7BFB828B49BF1A2022678AD8A0 *a3)
{
  NSMutableArray *retiredSubnetRouteSnapshots; // x19
  NSValue *v5; // x20

  if ( a3 )
  {
    if ( atomic_load(&self->_subnetRouteSnapshotReaders) )
    {
      retiredSubnetRouteSnapshots = self->_retiredSubnetRouteSnapshots;
      v5 = objc_retainAutoreleasedReturnValue(+[NSValue valueWithPointer:](&OBJC_CLASS___NSValue, "valueWithPointer:"));
      -[NSMutableArray addObject:](retiredSubnetRouteSnapshots, "addObject:", v5);
      objc_release(v5);
    }
    else
    {
      free(a3);
    }
  }
}
