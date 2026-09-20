// -[DLWTailscaleSocket hasPendingDemandTraffic] @ 0x100130e20
bool __cdecl -[DLWTailscaleSocket hasPendingDemandTraffic](DLWTailscaleSocket *self, SEL a2)
{
  bool v3; // w20
  NSMutableArray *v4; // x19

  if ( -[DLWLowSocket hasActiveLwipSockets](self, "hasActiveLwipSockets") )
    return 1;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket pendings](self, "pendings"));
  v3 = -[NSMutableArray count](v4, "count")
    || -[NSMutableArray count](self->_onDemandPackets, "count")
    || -[NSMutableArray count](self->_onDemandRequests, "count") != 0;
  objc_release(v4);
  return v3;
}
