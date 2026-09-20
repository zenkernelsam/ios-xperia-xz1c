// -[DLWNetworkUsage flushPendingCounters] @ 0x1000cc650
void __cdecl -[DLWNetworkUsage flushPendingCounters](DLWNetworkUsage *self, SEL a2)
{
  signed __int64 *p_pendingRejectReqs; // x8
  unsigned __int64 v3; // x27
  signed __int64 *p_pendingDirectReqs; // x8
  unsigned __int64 v5; // x26
  signed __int64 *p_pendingProxyReqs; // x8
  unsigned __int64 v7; // x25
  signed __int64 *p_pendingDirectInBytes; // x8
  __int64 v9; // x24
  signed __int64 *p_pendingDirectOutBytes; // x8
  __int64 v11; // x23
  signed __int64 *p_pendingProxyInBytes; // x8
  __int64 v13; // x22
  signed __int64 *p_pendingProxyOutBytes; // x8
  unsigned __int64 v15; // x10
  signed __int64 *p_pendingWifiInBytes; // x8
  unsigned __int64 v17; // x21
  signed __int64 *p_pendingWifiOutBytes; // x8
  unsigned __int64 v19; // x20
  signed __int64 *p_pendingCellularInBytes; // x8
  unsigned __int64 v21; // x19
  signed __int64 *p_pendingCellularOutBytes; // x8
  unsigned __int64 v23; // x28
  double Current; // d8
  double v25; // d0
  double v26; // d0
  double v27; // d0
  double v28; // d0
  double v29; // d0
  double v30; // d0
  double v31; // d0
  double v32; // d0
  __int64 v33; // [xsp+10h] [xbp-70h]

  p_pendingRejectReqs = &self->pendingRejectReqs;
  do
    v3 = __ldxr((unsigned __int64 *)p_pendingRejectReqs);
  while ( __stxr(0, (unsigned __int64 *)p_pendingRejectReqs) );
  p_pendingDirectReqs = &self->pendingDirectReqs;
  do
    v5 = __ldxr((unsigned __int64 *)p_pendingDirectReqs);
  while ( __stxr(0, (unsigned __int64 *)p_pendingDirectReqs) );
  p_pendingProxyReqs = &self->pendingProxyReqs;
  do
    v7 = __ldxr((unsigned __int64 *)p_pendingProxyReqs);
  while ( __stxr(0, (unsigned __int64 *)p_pendingProxyReqs) );
  p_pendingDirectInBytes = &self->pendingDirectInBytes;
  do
    v9 = __ldxr((unsigned __int64 *)p_pendingDirectInBytes);
  while ( __stxr(0, (unsigned __int64 *)p_pendingDirectInBytes) );
  p_pendingDirectOutBytes = &self->pendingDirectOutBytes;
  do
    v11 = __ldxr((unsigned __int64 *)p_pendingDirectOutBytes);
  while ( __stxr(0, (unsigned __int64 *)p_pendingDirectOutBytes) );
  p_pendingProxyInBytes = &self->pendingProxyInBytes;
  do
    v13 = __ldxr((unsigned __int64 *)p_pendingProxyInBytes);
  while ( __stxr(0, (unsigned __int64 *)p_pendingProxyInBytes) );
  p_pendingProxyOutBytes = &self->pendingProxyOutBytes;
  do
    v15 = __ldxr((unsigned __int64 *)p_pendingProxyOutBytes);
  while ( __stxr(0, (unsigned __int64 *)p_pendingProxyOutBytes) );
  v33 = v15;
  p_pendingWifiInBytes = &self->pendingWifiInBytes;
  do
    v17 = __ldxr((unsigned __int64 *)p_pendingWifiInBytes);
  while ( __stxr(0, (unsigned __int64 *)p_pendingWifiInBytes) );
  p_pendingWifiOutBytes = &self->pendingWifiOutBytes;
  do
    v19 = __ldxr((unsigned __int64 *)p_pendingWifiOutBytes);
  while ( __stxr(0, (unsigned __int64 *)p_pendingWifiOutBytes) );
  p_pendingCellularInBytes = &self->pendingCellularInBytes;
  do
    v21 = __ldxr((unsigned __int64 *)p_pendingCellularInBytes);
  while ( __stxr(0, (unsigned __int64 *)p_pendingCellularInBytes) );
  p_pendingCellularOutBytes = &self->pendingCellularOutBytes;
  do
    v23 = __ldxr((unsigned __int64 *)p_pendingCellularOutBytes);
  while ( __stxr(0, (unsigned __int64 *)p_pendingCellularOutBytes) );
  -[DLWNetworkStats setRejectReqs:](
    self->stats,
    "setRejectReqs:",
    (char *)-[DLWNetworkStats rejectReqs](self->stats, "rejectReqs") + v3);
  -[DLWNetworkStats setDirectReqs:](
    self->stats,
    "setDirectReqs:",
    (char *)-[DLWNetworkStats directReqs](self->stats, "directReqs") + v5);
  -[DLWNetworkStats setProxyReqs:](
    self->stats,
    "setProxyReqs:",
    (char *)-[DLWNetworkStats proxyReqs](self->stats, "proxyReqs") + v7);
  -[DLWNetworkStats setWifiInBytes:](
    self->stats,
    "setWifiInBytes:",
    (char *)-[DLWNetworkStats wifiInBytes](self->stats, "wifiInBytes") + v17);
  -[DLWNetworkStats setWifiOutBytes:](
    self->stats,
    "setWifiOutBytes:",
    (char *)-[DLWNetworkStats wifiOutBytes](self->stats, "wifiOutBytes") + v19);
  -[DLWNetworkStats setCellularInBytes:](
    self->stats,
    "setCellularInBytes:",
    (char *)-[DLWNetworkStats cellularInBytes](self->stats, "cellularInBytes") + v21);
  -[DLWNetworkStats setCellularOutBytes:](
    self->stats,
    "setCellularOutBytes:",
    (char *)-[DLWNetworkStats cellularOutBytes](self->stats, "cellularOutBytes") + v23);
  Current = CFAbsoluteTimeGetCurrent();
  if ( v9 >= 1 )
  {
    -[DLWNetworkStats directInActive](self->stats, "directInActive");
    v26 = Current - v25;
    if ( v26 > 0.0 )
      -[DLWNetworkStats setDirectInPerBytes:](
        self->stats,
        "setDirectInPerBytes:",
        (__int64)((double)(unsigned __int64)v9 / v26));
    -[DLWNetworkStats setDirectInActive:](self->stats, "setDirectInActive:", Current);
    -[DLWNetworkStats setDirectInBytes:](
      self->stats,
      "setDirectInBytes:",
      (char *)-[DLWNetworkStats directInBytes](self->stats, "directInBytes") + v9);
  }
  if ( v11 >= 1 )
  {
    -[DLWNetworkStats directOutActive](self->stats, "directOutActive");
    v28 = Current - v27;
    if ( v28 > 0.0 )
      -[DLWNetworkStats setDirectOutPerBytes:](
        self->stats,
        "setDirectOutPerBytes:",
        (__int64)((double)(unsigned __int64)v11 / v28));
    -[DLWNetworkStats setDirectOutActive:](self->stats, "setDirectOutActive:", Current);
    -[DLWNetworkStats setDirectOutBytes:](
      self->stats,
      "setDirectOutBytes:",
      (char *)-[DLWNetworkStats directOutBytes](self->stats, "directOutBytes") + v11);
  }
  if ( v13 >= 1 )
  {
    -[DLWNetworkStats proxyInActive](self->stats, "proxyInActive");
    v30 = Current - v29;
    if ( v30 > 0.0 )
      -[DLWNetworkStats setProxyInPerBytes:](
        self->stats,
        "setProxyInPerBytes:",
        (__int64)((double)(unsigned __int64)v13 / v30));
    -[DLWNetworkStats setProxyInActive:](self->stats, "setProxyInActive:", Current);
    -[DLWNetworkStats setProxyInBytes:](
      self->stats,
      "setProxyInBytes:",
      (char *)-[DLWNetworkStats proxyInBytes](self->stats, "proxyInBytes") + v13);
  }
  if ( v33 >= 1 )
  {
    -[DLWNetworkStats proxyOutActive](self->stats, "proxyOutActive");
    v32 = Current - v31;
    if ( v32 > 0.0 )
      -[DLWNetworkStats setProxyOutPerBytes:](
        self->stats,
        "setProxyOutPerBytes:",
        (__int64)((double)(unsigned __int64)v33 / v32));
    -[DLWNetworkStats setProxyOutActive:](self->stats, "setProxyOutActive:", Current);
    -[DLWNetworkStats setProxyOutBytes:](
      self->stats,
      "setProxyOutBytes:",
      (char *)-[DLWNetworkStats proxyOutBytes](self->stats, "proxyOutBytes") + v33);
  }
}
