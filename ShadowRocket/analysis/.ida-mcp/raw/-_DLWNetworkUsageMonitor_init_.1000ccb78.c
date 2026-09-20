// -[DLWNetworkUsageMonitor init] @ 0x1000ccb78
DLWNetworkUsageMonitor *__cdecl -[DLWNetworkUsageMonitor init](DLWNetworkUsageMonitor *self, SEL a2)
{
  __int64 v2; // x1
  DLWNetworkUsageMonitor *v3; // x19
  __int64 v4; // x0
  DLWNetworkStats *stats; // x8
  dispatch_queue_t v6; // x0
  OS_dispatch_queue *queue; // x8
  __int64 v8; // x1
  __int64 v9; // x0
  DLWTunnelControlChannel *controlChannel; // x8
  objc_super v12; // [xsp+0h] [xbp-20h] BYREF

  v12.receiver = self;
  v12.super_class = (Class)&OBJC_CLASS___DLWNetworkUsageMonitor;
  v3 = -[DLWNetworkUsageMonitor init](&v12, "init");
  if ( v3 )
  {
    v4 = objc_opt_new(&OBJC_CLASS___DLWNetworkStats, v2);
    stats = v3->stats;
    v3->stats = (DLWNetworkStats *)v4;
    objc_release(stats);
    v6 = dispatch_queue_create("DLWNetworkUsageMonitor.queue", 0);
    queue = v3->queue;
    v3->queue = (OS_dispatch_queue *)v6;
    objc_release(queue);
    v9 = objc_opt_new(&OBJC_CLASS___DLWTunnelControlChannel, v8);
    controlChannel = v3->controlChannel;
    v3->controlChannel = (DLWTunnelControlChannel *)v9;
    objc_release(controlChannel);
    -[DLWNetworkStats read](v3->stats, "read");
  }
  return v3;
}
