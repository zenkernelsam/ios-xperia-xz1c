// -[DLWTailscaleSocket hasSubnetRouteForAddress:IPv6:] @ 0x10012db00
bool __cdecl -[DLWTailscaleSocket hasSubnetRouteForAddress:IPv6:](
        DLWTailscaleSocket *self,
        SEL a2,
        const char *a3,
        bool a4)
{
  int v4; // w19
  unsigned int *p_subnetRouteSnapshotReaders; // x22
  unsigned int v7; // w8
  unsigned int *v8; // x8
  __int64 v9; // x23
  unsigned int *v10; // x21
  unsigned int *v11; // x0
  bool result; // w0
  unsigned int v13; // w8

  if ( !a3 )
    return 0;
  v4 = a4;
  p_subnetRouteSnapshotReaders = &self->_subnetRouteSnapshotReaders;
  do
    v7 = __ldaxr(p_subnetRouteSnapshotReaders);
  while ( __stlxr(v7 + 1, p_subnetRouteSnapshotReaders) );
  v8 = (unsigned int *)atomic_load((unsigned __int64 *)&self->_subnetRouteSnapshot);
  if ( v8 && (v9 = *v8, (int)v9 >= 1) )
  {
    v10 = v8 + 4;
    while ( 1 )
    {
      if ( *((unsigned __int8 *)v10 + 5) == v4 )
      {
        v11 = v4 ? v10 - 3 : v10;
        if ( (sub_10013B710(v11, (void *)a3) & 1) != 0 )
          break;
      }
      v10 = (unsigned int *)((char *)v10 + 18);
      if ( !--v9 )
        goto LABEL_13;
    }
    result = 1;
  }
  else
  {
LABEL_13:
    result = 0;
  }
  do
    v13 = __ldaxr(p_subnetRouteSnapshotReaders);
  while ( __stlxr(v13 - 1, p_subnetRouteSnapshotReaders) );
  return result;
}
